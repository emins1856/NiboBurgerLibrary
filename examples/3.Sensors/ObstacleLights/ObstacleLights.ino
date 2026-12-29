// Show how much infrared light comes back from obstacles in front.
// LEDs 1 and 2 show the left side, LEDs 4 and 3 the right side.
#include <NiboBurgerLib.h>
using namespace NiboBurger;

void setup()
{
    beginLeds();
    beginAnalog();
}

void loop()
{
    // Larger numbers mean closer or brighter objects. Ambient light is
    // already subtracted.
    const uint16_t left = irLeft();
    const uint16_t right = irRight();

    setLeds(left > 15, left > 40, right > 40, right > 15);
    delay(20);
}
