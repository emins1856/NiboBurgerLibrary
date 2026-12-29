// LEDs 1 to 3 light while their button is held. LED 4 changes with each press.
#include <NiboBurgerLib.h>
using namespace NiboBurger;

void setup()
{
    beginLeds();
    beginAnalog(); // the buttons are read through the analog converter
}

void loop()
{
    // The current state. Several buttons can be held together.
    const uint8_t state = buttons();
    if (!(state & ButtonsUnstable)) {
        setLed(1, state & ButtonA);
        setLed(2, state & ButtonB);
        setLed(3, state & ButtonC);
    }

    // Events tell what changed: 'A' is pressed, 'a' is released.
    const char event = readButtonEvent();
    if (event == 'A' || event == 'B' || event == 'C') {
        toggleLed(4);
    }
}
