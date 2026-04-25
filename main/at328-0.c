#define F_CPU 9830400UL
#include <avr/io.h>
#include <util/delay.h>

// ─── MOTOR 1 (all on PORTD) ───────────────────────────
#define M1_IN1  (1 << PD4)
#define M1_IN2  (1 << PD5)
#define M1_IN3  (1 << PD6)
#define M1_IN4  (1 << PD7)
#define M1_ALL  (M1_IN1 | M1_IN2 | M1_IN3 | M1_IN4)
#define M1_PNP  (1 << PD3)   // PNP1 base, Pin 5

// ─── MOTOR 2 (split across PORTB and PORTC) ───────────
#define M2_IN1  (1 << PB1)   // D9,  Pin 15
#define M2_IN2  (1 << PB2)   // D10, Pin 16
#define M2_IN3  (1 << PC2)   // A2,  Pin 25
#define M2_IN4  (1 << PC3)   // A3,  Pin 26
#define M2_PNP  (1 << PB0)   // D8,  Pin 14

#define STEP_DELAY_MS 2
// 1000ms / 2ms per step = 500 steps per second
#define STEPS_PER_SEC 500

// ─── HALF STEP SEQUENCES ──────────────────────────────
// Motor 1 step table (PORTD bits)
const uint8_t m1_steps[8] = {
    M1_IN1,
    M1_IN1 | M1_IN2,
    M1_IN2,
    M1_IN2 | M1_IN3,
    M1_IN3,
    M1_IN3 | M1_IN4,
    M1_IN4,
    M1_IN4 | M1_IN1,
};

// Motor 2 step table - split into port B and port C parts
// [0] = PORTB bits, [1] = PORTC bits
const uint8_t m2_steps_b[8] = {
    M2_IN1,
    M2_IN1 | M2_IN2,
    M2_IN2,
    M2_IN2,
    0,
    0,
    0,
    M2_IN1,
};
const uint8_t m2_steps_c[8] = {
    0,
    0,
    0,
    M2_IN3,
    M2_IN3,
    M2_IN3 | M2_IN4,
    M2_IN4,
    0,
};

// ─── INIT ─────────────────────────────────────────────
void init(void)
{
    // Motor 1 coils + PNP1 as outputs
    DDRD |= M1_ALL | M1_PNP;
    PORTD &= ~M1_ALL;
    PORTD |= M1_PNP;         // PNP off (HIGH = off)

    // Motor 2 coils + PNP2 as outputs
    DDRB |= M2_IN1 | M2_IN2 | M2_PNP;
    DDRC |= M2_IN3 | M2_IN4;
    PORTB &= ~(M2_IN1 | M2_IN2);
    PORTB |= M2_PNP;         // PNP off (HIGH = off)
    PORTC &= ~(M2_IN3 | M2_IN4);
}

// ─── STEP FUNCTIONS ───────────────────────────────────
void m1_step(uint8_t s)
{
    PORTD &= ~M1_ALL;
    PORTD |= m1_steps[s];
    _delay_ms(STEP_DELAY_MS);
}

void m2_step(uint8_t s)
{
    PORTB &= ~(M2_IN1 | M2_IN2);
    PORTC &= ~(M2_IN3 | M2_IN4);
    PORTB |= m2_steps_b[s];
    PORTC |= m2_steps_c[s];
    _delay_ms(STEP_DELAY_MS);
}

void m1_off(void) { PORTD &= ~M1_ALL; }
void m2_off(void)
{
    PORTB &= ~(M2_IN1 | M2_IN2);
    PORTC &= ~(M2_IN3 | M2_IN4);
}

// ─── MAIN ─────────────────────────────────────────────
int main(void)
{
    init();

    uint8_t s1 = 0;  // motor 1 step counter
    uint8_t s2 = 0;  // motor 2 step counter

    while (1)
    {
        // ── Motor 1 ON, Motor 2 OFF ──────────────────
        PORTD &= ~M1_PNP;        // M1 PNP on  (LOW = on)
        PORTB |=  M2_PNP;        // M2 PNP off (HIGH = off)

        for (uint16_t i = 0; i < STEPS_PER_SEC; i++)
        {
            m1_step(s1);
            m2_step(s2);         // still stepping, just no power
            s1 = (s1 + 1) % 8;
            s2 = (s2 + 1) % 8;
        }

        m1_off();

        // ── Motor 2 ON, Motor 1 OFF ──────────────────
        PORTD |=  M1_PNP;        // M1 PNP off (HIGH = off)
        PORTB &= ~M2_PNP;        // M2 PNP on  (LOW = on)

        for (uint16_t i = 0; i < STEPS_PER_SEC; i++)
        {
            m1_step(s1);         // still stepping, just no power
            m2_step(s2);
            s1 = (s1 + 1) % 8;
            s2 = (s2 + 1) % 8;
        }

        m2_off();
    }

    return 0;
}