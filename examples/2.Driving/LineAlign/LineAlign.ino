// Use a line to correct the direction. The heading of the robot becomes less
// accurate with every turn. A line across its path brings it back to a right angle.
//
// Run FloorCalibration first. Put the robot 5 to 20 cm in front of a dark line,
// roughly facing it, and press a button. It aligns itself, backs off, turns by
// 360 degrees and aligns again. LEDs 1 to 4: correction of the second time, one
// LED for each 2 degrees. All blink if it did not find the line.
#include <NiboBurgerLib.h>
using namespace NiboBurger;

void setup()
{
    begin();
}

void loop()
{
    waitForButton();
    delay(1000);
    bool ok = alignToLine();
    if (ok) {
        resetPose(); // now the heading is exactly 0
        ok = driveDistance(-60) && turn(360) && alignToLine();
    }
    if (ok) {
        showLevel(abs(updatePose().heading), 10);
    } else {
        for (uint8_t i = 0; i < 10; ++i) {
            showNumber(i & 1 ? 0 : 15);
            delay(250);
        }
    }
}
