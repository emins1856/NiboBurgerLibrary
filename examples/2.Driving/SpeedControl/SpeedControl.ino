// Constant speed with closed-loop control. A faster, B slower, C stop.
#include <NiboBurgerLib.h>
using namespace NiboBurger;

int16_t speed = 0; // mm/s

void setup()
{
    begin();
}

void loop()
{
    const char event = readButtonEvent();
    if (event == 'A' && speed < 100) {
        speed += 20;
    } else if (event == 'B' && speed > -100) {
        speed -= 20; // below zero the robot drives backward
    } else if (event == 'C') {
        speed = 0;
    }

    if (event) {
        setSpeed(speed); // the robot ramps to the new speed by itself
        showNumber(abs(speed) / 20);
    }

    if (driveState() == DriveStalled) {
        // A wheel was blocked and the motors were switched off.
        stop(); // confirms it, so that the next command is accepted
        speed = 0;
        setLeds(true, true, true, true);
    }
}
