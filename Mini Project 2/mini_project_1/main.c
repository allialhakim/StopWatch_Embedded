#include <avr/io.h>
#include <util/delay.h>
#include <avr/interrupt.h>

volatile unsigned char seconds = 0;
volatile unsigned char minutes = 0;
volatile unsigned char hours = 0;

volatile unsigned char mode = 0;       // 0 = up, 1 = down
volatile unsigned char Timer_Flag = 0;
volatile unsigned char is_paused = 0;

ISR(INT0_vect) {
    TCNT1 = 0;
    seconds = 0;
    minutes = 0;
    hours = 0;
    PORTD &= ~(1 << PD0);
}

ISR(INT1_vect) {
    TCCR1B &= ~((1 << CS12) | (1 << CS11) | (1 << CS10));
    is_paused = 1;
}

ISR(INT2_vect) {
    TCCR1B = (1 << WGM12) | (1 << CS12) | (1 << CS10);
    is_paused = 0;
    PORTD &= ~(1 << PD0);
}

ISR(TIMER1_COMPA_vect) {
    Timer_Flag = 1;
}

void INT0_Init(void) {
    MCUCR |= (1 << ISC01);
    GICR  |= (1 << INT0);
}

void INT1_Init(void) {
    MCUCR |= (1 << ISC11) | (1 << ISC10);
    GICR  |= (1 << INT1);
}

void INT2_Init(void) {
    MCUCSR &= ~(1 << ISC2);
    GICR   |= (1 << INT2);
}

void Timer1_Init(void) {
    TCNT1 = 0;
    TCCR1A = (1 << FOC1A);
    TCCR1B = (1 << WGM12) | (1 << CS12) | (1 << CS10);
    OCR1A = 15625;
    TIMSK |= (1 << OCIE1A);
}

void configure_IO_pins(void) {
    DDRD |= (1 << PD0) | (1 << PD4) | (1 << PD5);
    PORTD &= ~(1 << PD0);
    PORTD |=  (1 << PD4);
    PORTD &= ~(1 << PD5);

    DDRA = 0x3F;
    PORTA = 0x00;

    DDRC |= 0x0F;
    PORTC = 0x00;

    DDRD &= ~((1 << PD2) | (1 << PD3));
    PORTD |= (1 << PD2);

    DDRB &= ~0xFF;
    PORTB |= 0xFF;
}

void count(void) {
    if (mode == 0) {
        seconds++;
        if (seconds == 60) { seconds = 0; minutes++; }
        if (minutes == 60) { minutes = 0; hours++; }
        if (hours == 24)   { hours = 0; }
    } else {
        if (seconds == 0) {
            if (minutes == 0) {
                if (hours == 0) {
                    TCCR1B &= ~((1 << CS12) | (1 << CS11) | (1 << CS10));
                    is_paused = 1;
                    PORTD |= (1 << PD0);
                } else { hours--; minutes = 59; seconds = 59; }
            } else { minutes--; seconds = 59; }
        } else { seconds--; }
    }
}

void toggle_mode(void) {
    mode = !mode;
    if (mode == 0) {
        PORTD |= (1 << PD4);
        PORTD &= ~(1 << PD5);
    } else {
        PORTD |= (1 << PD5);
        PORTD &= ~(1 << PD4);
    }
}

void Display(void) {
    unsigned char d[6];
    d[0] = seconds % 10;
    d[1] = seconds / 10;
    d[2] = minutes % 10;
    d[3] = minutes / 10;
    d[4] = hours % 10;
    d[5] = hours / 10;

    for (unsigned char i = 0; i < 6; i++) {
        PORTC = (PORTC & 0xF0) | (d[i] & 0x0F);
        PORTA = (1 << (5 - i));
        _delay_ms(2);
        PORTA = 0x00;
    }
}

void adjust_time(void) {
    if (!(PINB & (1 << PB0))) { _delay_ms(30); if (!(PINB & (1 << PB0))) { if (hours > 0) hours--; while(!(PINB & (1<<PB0))); } }
    if (!(PINB & (1 << PB1))) { _delay_ms(30); if (!(PINB & (1 << PB1))) { if (hours < 23) hours++; while(!(PINB & (1<<PB1))); } }
    if (!(PINB & (1 << PB3))) { _delay_ms(30); if (!(PINB & (1 << PB3))) { if (minutes > 0) minutes--; while(!(PINB & (1<<PB3))); } }
    if (!(PINB & (1 << PB4))) { _delay_ms(30); if (!(PINB & (1 << PB4))) { if (minutes < 59) minutes++; while(!(PINB & (1<<PB4))); } }
    if (!(PINB & (1 << PB5))) { _delay_ms(30); if (!(PINB & (1 << PB5))) { if (seconds > 0) seconds--; while(!(PINB & (1<<PB5))); } }
    if (!(PINB & (1 << PB6))) { _delay_ms(30); if (!(PINB & (1 << PB6))) { if (seconds < 59) seconds++; while(!(PINB & (1<<PB6))); } }
    if (!(PINB & (1 << PB7))) { _delay_ms(30); if (!(PINB & (1 << PB7))) { toggle_mode(); while(!(PINB & (1<<PB7))); } }
}

int main(void) {
    configure_IO_pins();
    INT0_Init();
    INT1_Init();
    INT2_Init();
    Timer1_Init();
    sei();

    while (1) {
        Display();

        if (is_paused) {
            adjust_time();
        } else if (Timer_Flag) {
            count();
            Timer_Flag = 0;
        }
    }
}
