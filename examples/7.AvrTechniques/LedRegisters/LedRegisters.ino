// The same light pattern in three ways. Press A for the next one.
//
// 1. The library: easy to read, checks the LED number.
// 2. Arduino functions: work with every pin, look it up in tables each time.
// 3. Registers of the ATmega16A: one instruction, but only for this chip.
//
// LEDs 1 to 4 are connected to the pins PB1 to PB4. Port B has three
// registers: DDRB selects outputs, PORTB sets their level, PINB reads them.
#include <NiboBurgerLib.h>
using namespace NiboBurger;

uint8_t method = 1;

void light(bool on)
{
    switch (method) {
    case 1:
        setLed(1, on);
        break;
    case 2:
        digitalWrite(IO_LED1, on ? HIGH : LOW);
        break;
    case 3:
        // Bits other than PB1 keep their value. For one bit, the compiler uses
        // the instructions SBI and CBI, which an interrupt cannot split.
        if (on) {
            PORTB |= _BV(PB1);
        } else {
            PORTB &= ~_BV(PB1);
        }
        break;
    }
}

void setup()
{
    beginLeds();
    beginAnalog(); // buttons
    // The library already did this. It is the same as pinMode(..., OUTPUT).
    DDRB |= _BV(PB1);
}

void loop()
{
    light(true);
    delay(250);
    light(false);
    delay(250);
    if (readButtonEvent() == 'a') {
        method = method % 3 + 1;
        // Several bits at once: show the method on LEDs 2 to 4.
        PORTB = (PORTB & ~(_BV(PB2) | _BV(PB3) | _BV(PB4))) | _BV(PB1 + method);
    }
}
