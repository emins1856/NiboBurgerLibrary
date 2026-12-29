// Blink LED 1 once per second.
#include <NiboBurgerLib.h>
using namespace NiboBurger;

void setup()
{
    beginLeds();
}

void loop()
{
    setLed(1, true);
    delay(500);
    setLed(1, false);
    delay(500);
}
