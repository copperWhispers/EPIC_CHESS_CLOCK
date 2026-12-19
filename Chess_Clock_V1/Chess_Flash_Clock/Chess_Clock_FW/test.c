#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdint.h>

static volatile uint32_t ms;
ISR(TIMER0_COMPA_vect) { ms++; }

int main(void)
{
    DDRB  = (1 << PB1) | (1 << PB3);
    PORTB = (1 << PB0) | (1 << PB2);

    TCCR0A = (1 << WGM01);
    TCCR0B = (1 << CS01) | (1 << CS00);
    OCR0A  = 124;
    TIMSK  = (1 << OCIE0A);
    sei();

    for (;;) {
        uint32_t t;
        cli(); t = ms; sei();

        if (t & 512) PORTB |= (1 << PB1); else PORTB &= ~(1 << PB1);

        if (!(PINB & ((1 << PB0) | (1 << PB2))))
            PORTB |= (1 << PB3);
        else
            PORTB &= ~(1 << PB3);
    }
}
