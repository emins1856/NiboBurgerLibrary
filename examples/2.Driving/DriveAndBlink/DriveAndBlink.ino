// Do several things at once: drive a distance while an LED keeps blinking.
// Button A starts the movement, button B cancels it.
#include <NiboBurgerLib.h>
using namespace NiboBurger;

unsigned long lastBlink;

void setup()
{
    begin();
}

void loop()
{
    const char event = readButtonEvent();
    if (event == 'a') {       // on release, so that your hand is out of the way
        startDistance(500);   // returns immediately
    } else if (event == 'B') {
        stop();
    }

    if (millis() - lastBlink >= 200) {
        lastBlink = millis();
        toggleLed(1);
    }

    setLed(2, isMoving());
    setLed(3, driveState() == DriveDone);
    setLed(4, driveState() == DriveStalled);
}
