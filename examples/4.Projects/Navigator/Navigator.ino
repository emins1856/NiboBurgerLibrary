// Drive to a point one metre ahead, find a way around obstacles and return.
//
// A: go. Hold your hand away from the sensors when you press the button: the
// robot first learns the readings with nothing in front of it.
#include <NiboBurgerLib.h>
using namespace NiboBurger;

void setup()
{
    begin();
}

void loop()
{
    waitForButton();
    setLeds(false, false, false, false);
    delay(1000);
    if (!calibrateObstacles()) { // something is too close
        setLed(4, true);
        return;
    }
    resetPose();

    const bool there = navigateTo(1000, 0);
    setLed(1, there);
    delay(1000);
    const bool back = navigateTo(0, 0) && turnTo(0);
    setLed(2, back);
    setLed(4, !there || !back);
}
