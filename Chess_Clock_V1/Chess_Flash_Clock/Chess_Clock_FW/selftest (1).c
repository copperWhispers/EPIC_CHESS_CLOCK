/*
 * Flash chess timer - autonomous self test.
 *
 * Runs unattended. No button presses, nothing to unplug.
 * Repeats a fixed sequence forever.
 *
 *   PB1  LED1        PB3  LED2 (green)
 *   PB0  START in    PB2  TIME in      PB4  tone out
 *
 * SEQUENCE (about 17 s per loop):
 *
 *   1. RESET CAUSE   LED1 blinks a code, fast (150 ms on / 250 off)
 *                      1 = power-on          (normal, expected)
 *                      2 = external reset    (RESET pin pulled low)
 *                      3 = brown-out
 *                      4 = watchdog
 *                      5 = unknown
 *   2. pause 1 s, both dark
 *   3. HEARTBEAT     LED2 blinks 5 times at exactly 1.000 Hz.
 *                    Time it. 5 blinks should take 5.0 s. If it takes
 *                    4.5 or 5.5, the RC oscillator is off by that ratio.
 *   4. TONE          LED1 solid, 2703 Hz on PB4, for 3 s.
 *   5. INPUTS        4 s. LED1 mirrors the START pin, LED2 the TIME
 *                    pin. Both should stay DARK when untouched. A lit
 *                    LED means that pin is being held low.
 *   6. pause 2 s, both dark, then repeat.
 *
 * If step 1 comes round more often than every ~17 s, the chip is
 * resetting, and the code tells you what is doing it.
 */

#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdint.h>

#define BTN_START   PB0
#define LED1        PB1
#define BTN_TIME    PB2
#define LED2        PB3
#define TONE_PIN    PB4

#define TONE_TOP    184

static volatile uint16_t timer_ms;

ISR(TIMER0_COMPA_vect)
{
    if (timer_ms) {
        timer_ms--;
    }
}

/* Single-byte test, so the read cannot be torn. */
static uint8_t timer_running(void)
{
    uint8_t r;

    cli();
    r = (timer_ms != 0);
    sei();
    return r;
}

static void wait_ms(uint16_t ms)
{
    cli();
    timer_ms = ms;
    sei();

    while (timer_running()) {
        ;
    }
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

static void led(uint8_t pin, uint8_t on)
{
    if (on) {
        PORTB |= (uint8_t)(1 << pin);
    } else {
        PORTB &= (uint8_t)~(1 << pin);
    }
}

int main(void)
{
    uint8_t code;
    uint8_t flags = MCUSR;

    MCUSR = 0;

    if (flags & (1 << PORF)) {
        code = 1;
    } else if (flags & (1 << EXTRF)) {
        code = 2;
    } else if (flags & (1 << BORF)) {
        code = 3;
    } else if (flags & (1 << WDRF)) {
        code = 4;
    } else {
        code = 5;
    }

    DDRB  = (1 << LED1) | (1 << LED2) | (1 << TONE_PIN);
    PORTB = (1 << BTN_START) | (1 << BTN_TIME);

    /* Timer0: CTC, /64 -> 125 kHz. 125000 / (124 + 1) = 1000 Hz. */
    TCCR0A = (1 << WGM01);
    TCCR0B = (1 << CS01) | (1 << CS00);
    OCR0A  = 124;
    TIMSK  = (1 << OCIE0A);

    sei();

    for (;;) {
        uint8_t i;

        /* 1. reset cause */
        for (i = 0; i < code; i++) {
            led(LED1, 1);
            wait_ms(150);
            led(LED1, 0);
            wait_ms(250);
        }

        /* 2. gap */
        wait_ms(1000);

        /* 3. heartbeat, 1.000 Hz */
        for (i = 0; i < 5; i++) {
            led(LED2, 1);
            wait_ms(500);
            led(LED2, 0);
            wait_ms(500);
        }

        /* 4. tone */
        led(LED1, 1);
        tone_on();
        wait_ms(3000);
        tone_off();
        led(LED1, 0);

        wait_ms(500);

        /* 5. input levels, both should stay dark */
        cli();
        timer_ms = 4000;
        sei();

        while (timer_running()) {
            uint8_t p = PINB;
            led(LED1, (p & (1 << BTN_START)) ? 0 : 1);
            led(LED2, (p & (1 << BTN_TIME))  ? 0 : 1);
        }
        led(LED1, 0);
        led(LED2, 0);

        /* 6. gap */
        wait_ms(2000);
    }
}
