// Drive to points on the floor, given in millimetres from the start.
// x is forward, y is to the left. Calibrate the drive first.
//
// A: a smooth path without stops. B: the same points, exactly and with stops.
// Both end where they started, so you can compare the errors.
#include <NiboBurgerLib.h>
using namespace NiboBurger;

const Waypoint path[] = {{300, 0}, {450, 150}, {300, 300}, {0, 300}, {0, 0}};

void setup()
{
    begin();
}

void loop()
{
    const uint8_t button = waitForButton();
    delay(500);
    resetPose();

    bool ok = true;
    if (button == ButtonA) {
        ok = drivePath(path);
    } else {
        for (const Waypoint &point : path) {
            ok = ok && driveTo(point.x, point.y);
        }
    }
    ok = ok && turnTo(0); // look in the original direction
    setLed(1, ok);
    setLed(4, !ok); // blocked
}
