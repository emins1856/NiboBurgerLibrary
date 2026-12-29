// Blink two LEDs at different rates without stopping the program.
#include <NiboBurgerLib.h>
using namespace NiboBurger;

unsigned long lastSlow;
unsigned long lastFast;

void setup()
{
    beginLeds();
}

void loop()
{
    const unsigned long now = millis();

    // Subtracting also works when millis() starts again from zero.
    if (now - lastSlow >= 500) {
        lastSlow = now;
        toggleLed(1);
    }
    if (now - lastFast >= 120) {
        lastFast = now;
        toggleLed(4);
    }
}
