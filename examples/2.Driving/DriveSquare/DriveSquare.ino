// Drive a square with 200 mm sides. Press any button to start.
#include <NiboBurgerLib.h>
using namespace NiboBurger;

void setup()
{
    begin();
}

void loop()
{
    showNumber(0);
    waitForButton();
    delay(500); // time to take your hand away

    for (uint8_t side = 1; side <= 4; ++side) {
        showNumber(side);
        // Both functions return false if the robot is blocked.
        if (!driveDistance(200) || !turn(90)) {
            setLeds(true, true, true, true);
            waitForButton();
            return;
        }
    }
}
