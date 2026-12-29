// Explore an area without leaving it, with behaviours in order of priority.
//
// Mark the border with dark tape on a bright floor. Run FloorCalibration first,
// put the robot inside and press any button. Press again to stop.
// Do not use a table edge as the border: the robot would fall.
//
// Every behaviour returns true if it wants to drive. The first in the list wins.
// LEDs 1 to 3 show which one is active.
#include <NiboBehavior.h>
#include <NiboBurgerLib.h>
using namespace NiboBurger;

bool leaveBorder()
{
    if (!lineVisible()) return false;
    setLeds(true, false, false, false);
    const bool left = linePosition() < 0; // where the border is
    stopMotors();
    driveDistance(-60);
    turn(left ? -110 : 110);
    return true;
}

bool avoidObstacle()
{
    const uint8_t seen = obstacles();
    if (!seen) return false;
    setLeds(false, true, false, false);
    if (seen & ObstacleLeft) {
        setSpeed(50, -50);
    } else {
        setSpeed(-50, 50);
    }
    return true;
}

bool explore()
{
    setLeds(false, false, true, false);
    setSpeed(70, 65); // slightly curved, so that it finds new places
    return true;
}

Behavior *const behaviors[] = {leaveBorder, avoidObstacle, explore};
bool running = false;

void setup()
{
    begin();
}

void loop()
{
    const char event = readButtonEvent();
    if (event == 'a' || event == 'b' || event == 'c') {
        running = !running;
        stop();
    }
    if (running) {
        runBehaviors(behaviors);
        if (driveState() == DriveStalled) stop(); // allows a new attempt
    }
}
