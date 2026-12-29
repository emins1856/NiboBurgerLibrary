// Position estimate: drive away, then find the way back.
//
// The library adds up all wheel movements in the background. The robot drives
// a fixed path, asks where it is, turns towards the start and returns. Wheel
// slip slowly adds errors.
#include <NiboBurgerLib.h>
using namespace NiboBurger;

void setup()
{
    begin();
}

void loop()
{
    waitForButton();
    delay(500);
    resetPose(); // this place is x = 0, y = 0, heading = 0

    if (!driveDistance(250) || !turn(100) || !driveArc(200, 60)) return;
    delay(200); // let the wheels come to rest

    // Direction and distance from here to the start.
    Pose position = updatePose();
    const float x = position.x;
    const float y = position.y;
    int16_t angle = round(atan2(-y, -x) * RAD_TO_DEG) - position.heading;
    if (angle > 180) angle -= 360;
    if (angle < -180) angle += 360;

    if (!turn(angle) || !driveDistance(round(sqrt(x * x + y * y)))) return;
    position = updatePose();
    turn(-position.heading); // face the original direction
}
