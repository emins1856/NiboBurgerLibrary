// How much does the measured distance change when the robot drives roughly?
//
// The wheels count their own turns. They cannot notice when they slip. But
// between two strips of tape the real distance never changes. If the wheels
// count more on a rough ride than on a smooth one, slip is the likely reason.
// Encoder errors and a crooked path have the same effect, so the result is an
// estimate. Runs that turn by more than 8 degrees are not used. A simulation
// without any slip still showed differences of a few millimetres.
//
// Strips: 500 mm apart. Put the robot about 10 cm before the first one.
// A: five smooth and five rough runs. Then the LEDs show the difference in mm,
// digit by digit. LED 1: clearly larger than the errors above, slip is likely.
// LED 4: a run failed. Run MotorCheck first and store its result.
#include <NiboDiagnostics.h>
#include <NiboRace.h>
using namespace NiboBurger;

LapTimer timer;

// Distance between the strips as counted by the wheels, 0 if that fails.
uint16_t measure(bool rough)
{
    setAcceleration(rough ? 3000 : 150);
    timer.start();
    const unsigned long begun = millis();
    bool finished = false;
    while (!finished && millis() - begun < 30000 && driveState() != DriveStalled) {
        // Rough: sudden starts and hard stops, several times per second.
        setSpeed(!rough ? 50 : millis() % 600 < 400 ? 80 : 0);
        finished = timer.update();
    }
    setAcceleration(150);
    stop();
    delay(1000);
    const uint16_t distance = finished && abs(timer.lapTurn()) <= 8 ? timer.lapDistance() : 0;
    if (!distance || !driveDistance(-(int16_t)(distance + 150), 50)) return 0;
    return distance;
}

void setup()
{
    begin();
    loadMotors();
}

void loop()
{
    waitForButton();
    delay(1000);
    Statistics smooth, rough;
    for (uint8_t i = 0; i < 5; ++i) {
        const uint16_t a = measure(false);
        const uint16_t b = a ? measure(true) : 0;
        if (!b) {
            setLed(4, true); // strip not found, crooked or blocked
            return;
        }
        smooth.add(a);
        rough.add(b);
    }
    const float difference = rough.mean() - smooth.mean();
    showDigits(round(fabs(difference)));
    setLed(1, difference > 8 + 2 * max(smooth.deviation(), rough.deviation()));
}
