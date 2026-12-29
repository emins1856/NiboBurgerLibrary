// Timer2 dims the LEDs in the background, while loop() has nothing to do.
//
// The library uses Timer0 and Timer1. Timer2 is free. Here it counts to 74 and
// starts again: 15 MHz / 8 / 75 = 25,000 interrupts per second. The interrupt
// switches the LEDs on for a part of 100 steps, which the eye sees as
// brightness (software PWM, 250 Hz).
#include <NiboBurgerLib.h>
using namespace NiboBurger;

// Shared with the interrupt, therefore volatile. One byte is read and written
// in one instruction. For larger variables, use noInterrupts() around it.
volatile uint8_t brightness[4];

ISR(TIMER2_COMP_vect)
{
    static uint8_t step;
    uint8_t lights = 0;
    // Keep interrupts short. This one runs every 600 clock cycles.
    if (step < brightness[0]) lights |= _BV(PB1);
    if (step < brightness[1]) lights |= _BV(PB2);
    if (step < brightness[2]) lights |= _BV(PB3);
    if (step < brightness[3]) lights |= _BV(PB4);
    PORTB = (PORTB & ~(_BV(PB1) | _BV(PB2) | _BV(PB3) | _BV(PB4))) | lights;
    if (++step >= 100) step = 0;
}

void setup()
{
    beginLeds();
    OCR2 = 74;                       // compare value
    TCCR2 = _BV(WGM21) | _BV(CS21);  // clear on compare, clock / 8
    TIMSK |= _BV(OCIE2);             // allow the interrupt, keep other bits
}

void loop()
{
    // A wave of light. The interrupt does the timing.
    for (uint8_t i = 0; i < 4; ++i) {
        const uint8_t phase = (millis() / 8 + i * 50) % 200;
        const uint8_t level = phase < 100 ? phase : 200 - phase;
        brightness[i] = (uint16_t)level * level / 100; // the eye is not linear
    }
}
