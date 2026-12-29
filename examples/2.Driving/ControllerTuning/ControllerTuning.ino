// Compare controller settings. A: soft. B: default. C: stiff.
//
// The controller compares where each wheel is with where it should be:
//   PWM = feed-forward * speed + kp * error + ki * (sum of errors)
// A soft controller reacts slowly when you brake a wheel with a finger.
// A stiff one reacts strongly but may start to shake.
#include <NiboBurgerLib.h>
using namespace NiboBurger;

void setup()
{
    begin();
}

void loop()
{
    const uint8_t button = waitForButton();
    delay(500);

    if (button == ButtonA) {
        setDriveGains(6, 10, 8); // kp, ki, feed-forward
    } else if (button == ButtonB) {
        setDriveGains(24, 40, 8);
    } else if (button == ButtonC) {
        setDriveGains(60, 100, 8);
    }

    setSpeed(60);
    delay(3000);
    stop();
}
