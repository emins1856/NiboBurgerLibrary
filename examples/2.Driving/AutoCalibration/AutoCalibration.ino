// Let the robot measure its own wheels with black tape on a bright floor.
//
// You need: floor sensors calibrated with FloorCalibration, and two parallel
// strips of tape. Their front edges must be exactly 500 mm apart.
//
// A: Put the robot 50 to 150 mm in front of the first strip, pointing straight
//    at it. It drives across both strips and counts wheel ticks.
// B: Put the robot on one strip, with the middle between its wheels on the
//    tape. It turns about three and a half times.
// C: Store the result. begin() loads it in all other sketches.
//
// LED 1: distance measured, LED 2: turn measured, LED 3: stored, LED 4: failed.
#include <NiboBurgerLib.h>
using namespace NiboBurger;

const uint16_t TapeDistance = 500; // mm, front edge to front edge

void setup()
{
    begin();
}

void loop()
{
    const uint8_t button = waitForButton();
    delay(1000); // time to take your hand away

    bool ok = true;
    if (button == ButtonA) {
        ok = calibrateDistance(TapeDistance);
        setLed(1, ok);
    } else if (button == ButtonB) {
        ok = calibrateTurn();
        setLed(2, ok);
    } else if (button == ButtonC) {
        ok = saveDriveCalibration();
        setLed(3, ok);
    }
    setLed(4, !ok);
}
