// Measure your robot by hand, so that millimetres and degrees are accurate.
// The AutoCalibration sketch does the same with black tape.
//
// A: drives 1000 mm. Measure the real distance in mm, then calculate
//    ticks per metre = 705 * 1000 / measured
// B: turns ten times to the left. Estimate the real angle in degrees, then
//    ticks per turn = 500 * 3600 / measured
// C: drives back 1000 mm.
//
// Enter the results below, upload again and check. If the result is still not
// exact, use your own numbers instead of 705 and 500 in the calculation.
// When you are satisfied, set StoreValues to true and upload once more. After
// that, begin() loads the values in all your sketches.
#include <NiboBurgerLib.h>
using namespace NiboBurger;

const uint16_t TicksPerMeter = 705;
const uint16_t TicksPerTurn = 500;
const bool StoreValues = false;

void setup()
{
    begin();
    setDriveCalibration(TicksPerMeter, TicksPerTurn);
    if (StoreValues) {
        setLed(2, saveDriveCalibration());
    }
}

void loop()
{
    const uint8_t button = waitForButton();
    delay(500);

    bool ok = true;
    if (button == ButtonA) {
        ok = driveDistance(1000);
    } else if (button == ButtonB) {
        ok = turn(3600);
    } else if (button == ButtonC) {
        ok = driveDistance(-1000);
    }
    setLed(1, ok);  // finished
    setLed(4, !ok); // blocked
}
