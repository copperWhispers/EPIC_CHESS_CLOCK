/*
 * Flash chess timer
 * ATtiny85-20SU @ 8 MHz internal RC (lfuse 0xE2)
 *
 * Repeating interval buzzer for timed flash chess rounds.
 * 3 s buzz, then 10 / 20 / 30 s of silence, repeating until stopped.
 *
 * PIN MAP
 *   PB0  pin 5   START/STOP button, active low, 10k pull-up
 *   PB1  pin 6   LED1, running indicator
 *   PB2  pin 7   TIME button, active low, 10k pull-up
 *   PB3  pin 2   LED2, setting indicator
 *   PB4  pin 3   OC1B tone output -> 10k/1k divider -> LM386
 *   PB5  pin 1   RESET button, 10k pull-up
 *
 * OPERATION
 *   Power-up   LED2 blinks 1/2/3 to show the saved setting.
 *   TIME       idle only. Cycles 10 -> 20 -> 30 s, confirmed by
 *              1/2/3 blinks on LED2. Stored in EEPROM.
 *   START      begins the cycle, LED1 solid. Press again to stop.
 *
 * DESIGN NOTES
 *   Timer0 gives a 1 ms tick that debounces both buttons and runs the
 *   interval countdown. Timer1 generates the tone on OC1B.
 *
 *   Everything the main loop reads from the ISR is a single byte, so
 *   no read can be torn by an interrupt landing mid-access. The main
 *   loop never blocks waiting on a pin, so noise on a button line
 *   cannot wedge it.
 *
 *   Timer1 COM1B1:0 is deliberately 10, not 01. Setting 01 also drives
 *   the complementary OC1B output on PB3 and would take over LED2.
 *
 * HARDWARE
 *   100nF at the ATtiny and bulk capacitance at the LM386 are both
 *   required, not optional. Without them the rail collapses when the
 *   tone starts and the buzz cuts out part way through.
 */

#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/eeprom.h>
#include <util/delay.h>
#include <stdint.h>

#define BTN_START   PB0
#define LED_RUN     PB1
#define BTN_TIME    PB2
#define LED_SET     PB3
#define TONE_PIN    PB4

/* Timer1 /16 -> 500 kHz. 500000 / (184 + 1) = 2703 Hz.
 * Near peak ear sensitivity, and where a small driver moves air. */
#define TONE_TOP    184

/* Ticks per real second. 1000 assumes the RC is exactly 8 MHz.
 * To calibrate: measure the tone on PB4, nominal 2703 Hz, and scale
 * this by the same ratio. 2760 Hz measured -> 1000 * 2760/2703 = 1021. */
#define MS_PER_SEC  1000U

#define BUZZ_MS     (3U * MS_PER_SEC)
#define DEBOUNCE_MS 25

#define EE_SETTING  ((uint8_t *)0)

static const uint8_t secs[3] = { 10, 20, 30 };

/* Set by the ISR, cleared by the main loop. Single byte = atomic. */
static volatile uint8_t ev_start;
static volatile uint8_t ev_time;
static volatile uint8_t timer_done;

/* Written by main under cli(), owned by the ISR otherwise. */
static volatile uint16_t timer_ms;

ISR(TIMER0_COMPA_vect)
{
    static uint8_t n_start;
    static uint8_t n_time;
    static uint8_t lv_start = 1;
    static uint8_t lv_time  = 1;

    uint8_t p = PINB;
    uint8_t s;

    s = (p & (1 << BTN_START)) ? 1 : 0;
    if (s == lv_start) {
        n_start = 0;
    } else if (++n_start >= DEBOUNCE_MS) {
        lv_start = s;
        n_start  = 0;
        if (s == 0) {
            ev_start = 1;
        }
    }

    s = (p & (1 << BTN_TIME)) ? 1 : 0;
    if (s == lv_time) {
        n_time = 0;
    } else if (++n_time >= DEBOUNCE_MS) {
        lv_time = s;
        n_time  = 0;
        if (s == 0) {
            ev_time = 1;
        }
    }

    if (timer_ms) {
        if (--timer_ms == 0) {
            timer_done = 1;
        }
    }
}

static void timer_set(uint16_t ms)
{
    cli();
    timer_done = 0;
    timer_ms   = ms;
    sei();
}

static void timer_stop(void)
{
    cli();
    timer_ms   = 0;
    timer_done = 0;
    sei();
}

static void tone_on(void)
{
    OCR1C = TONE_TOP;
    OCR1B = TONE_TOP / 2;

    GTCCR |= (1 << PWM1B) | (1 << COM1B1);
    GTCCR &= (uint8_t)~(1 << COM1B0);

    TCCR1 = (1 << CTC1) | (1 << CS12) | (1 << CS10);
}

static void tone_off(void)
{
    TCCR1 = 0;
    GTCCR &= (uint8_t)~((1 << PWM1B) | (1 << COM1B1) | (1 << COM1B0));
    PORTB &= (uint8_t)~(1 << TONE_PIN);
}

static void blink(uint8_t n)
{
    while (n--) {
        PORTB |= (1 << LED_SET);
        _delay_ms(120);
        PORTB &= (uint8_t)~(1 << LED_SET);
        _delay_ms(220);
    }
}

int main(void)
{
    uint8_t setting;
    uint8_t running = 0;
    uint8_t buzzing = 0;

    DDRB  = (1 << LED_RUN) | (1 << LED_SET) | (1 << TONE_PIN);
    PORTB = (1 << BTN_START) | (1 << BTN_TIME);

    /* Timer0: CTC, /64 -> 125 kHz. 125000 / (124 + 1) = 1000 Hz. */
    TCCR0A = (1 << WGM01);
    TCCR0B = (1 << CS01) | (1 << CS00);
    OCR0A  = 124;
    TIMSK  = (1 << OCIE0A);

    /* Blank EEPROM reads back as 0xFF. */
    setting = eeprom_read_byte(EE_SETTING);
    if (setting > 2) {
        setting = 0;
    }

    sei();

    blink((uint8_t)(setting + 1));

    for (;;) {
        if (ev_start) {
            ev_start = 0;

            if (running) {
                tone_off();
                timer_stop();
                PORTB  &= (uint8_t)~(1 << LED_RUN);
                running = 0;
                buzzing = 0;
            } else {
                PORTB  |= (1 << LED_RUN);
                running = 1;
                buzzing = 1;
                tone_on();
                timer_set(BUZZ_MS);
            }
        }

        if (!running) {
            if (ev_time) {
                ev_time = 0;
                setting = (uint8_t)((setting + 1) % 3);
                eeprom_update_byte(EE_SETTING, setting);
                blink((uint8_t)(setting + 1));
            }
            continue;
        }

        if (timer_done) {
            timer_done = 0;

            if (buzzing) {
                tone_off();
                buzzing = 0;
                timer_set((uint16_t)secs[setting] * MS_PER_SEC);
            } else {
                tone_on();
                buzzing = 1;
                timer_set(BUZZ_MS);
            }
        }
    }
}
