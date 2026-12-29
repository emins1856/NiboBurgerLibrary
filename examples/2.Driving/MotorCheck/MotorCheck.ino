// Measure both motors and let the controller use the result.
//
// The robot drives about 50 cm forward and back. Leave free space around it.
// A: measure. The LEDs then show the difference between the motors:
//    LED 1 the left one is faster, LED 4 the right one, all off below 5 %.
// B: show the top speeds, left then right, in mm/s. Each digit is binary.
// C: store the result. Sketches use it after loadMotors().
#include <NiboDiagnostics.h>
using namespace NiboBurger;

void setup()
{
    begin();
    loadMotors(); // ignored if nothing is stored
}

void loop()
{
    const uint8_t button = waitForButton();
    delay(1000);
    const MotorReport report = motorReport();
    if (button == ButtonA) {
        if (calibrateMotors()) {
            const int8_t imbalance = motorReport().imbalance;
            setLeds(imbalance > 5, false, false, imbalance < -5);
        } else {
            setLeds(true, true, true, true); // blocked, or very weak motors
        }
    } else if (button == ButtonB) {
        showDigits(report.topSpeedLeft);
        delay(1500);
        showDigits(report.topSpeedRight);
    } else if (button == ButtonC) {
        setLed(2, saveMotors());
    }
}
