// Recognize the fields of the NIBO colour card. Run FloorCalibration first.
//
// Needs the red, green and blue bricks in the three floor slots, the blue
// one on the left and the red one on the right.
#include <NiboBurgerLib.h>
using namespace NiboBurger;

void setup()
{
    beginLeds();
    beginSurface();
}

void loop()
{
    // The same LED patterns as in the original NIBO Burger tutorial.
    switch (detectColor()) {
    case ColorBlue:
        setLeds(0, 1, 1, 0);
        break;
    case ColorRed:
        setLeds(1, 0, 0, 1);
        break;
    case ColorGreen:
        setLeds(1, 1, 0, 0);
        break;
    case ColorYellow:
        setLeds(0, 0, 1, 1);
        break;
    default:
        setLeds(0, 0, 0, 0);
    }
    delay(20);
}
