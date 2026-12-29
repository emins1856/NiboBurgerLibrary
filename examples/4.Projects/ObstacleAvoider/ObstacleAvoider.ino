// Drive around and turn away from obstacles. Any button starts and stops.
#include <NiboBurgerLib.h>
using namespace NiboBurger;

bool running = false;

// Back off, then turn. Both calls wait until the movement is finished.
void escape(int16_t degrees)
{
    driveDistance(-60);
    turn(degrees);
}

void setup()
{
    begin();
    setDriveTimeout(500); // stop if the loop below ever hangs
}

void loop()
{
    const char event = readButtonEvent();
    if (event == 'a' || event == 'b' || event == 'c') {
        running = !running;
        delay(300);
    }
    if (!running) {
        stop();
        return;
    }
    if (batteryBelow(3700)) {
        running = false; // weak batteries make sensors and motors unreliable
        return;
    }

    const uint8_t found = obstacles();
    setLed(1, found & ObstacleLeft);
    setLed(4, found & ObstacleRight);

    if (driveState() == DriveStalled) {
        escape(120); // pushed against something the sensors did not see
    } else if (found == (ObstacleLeft | ObstacleRight)) {
        escape(100);
    } else if (found == ObstacleLeft) {
        setSpeed(70, -20); // curve to the right
    } else if (found == ObstacleRight) {
        setSpeed(-20, 70);
    } else {
        setSpeed(80);
    }
}
