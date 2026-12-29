// First motor check. LIFT THE WHEELS before switching the robot on.
//
// Hold A: left wheel forward.   Hold B: right wheel forward.
// Hold C: both wheels backward. Release the button to stop.
#include <NiboBurgerLib.h>
using namespace NiboBurger;

const int16_t Power = 300; // -1022 (full backward) to 1022 (full forward)

void setup()
{
    begin();
}

void loop()
{
    switch (buttons()) {
    case ButtonA:
        setMotorPwm(Power, 0);
        break;
    case ButtonB:
        setMotorPwm(0, Power);
        break;
    case ButtonC:
        setMotorPwm(-Power, -Power);
        break;
    default:
        stopMotors();
    }

    // Each LED pair follows one encoder and changes every four ticks.
    int16_t left, right;
    readTicks(left, right);
    setLeds(left & 4, left & 8, right & 8, right & 4);
}
