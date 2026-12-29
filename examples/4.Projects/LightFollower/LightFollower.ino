// Drive towards infrared light: an incandescent bulb, a candle lantern or the sun.
// White LED lamps contain almost no infrared light and do not work.
//
// Uses the outer IR bricks without their own light. A: start, any button stops.
#include <NiboBurgerLib.h>
using namespace NiboBurger;

const int16_t Speed = 70;
bool running;
Smoother<2> left, right;

void setup()
{
    begin();
    setDriveTimeout(500); // stop if the loop below ever hangs
}

void loop()
{
    if (readButtonEvent() >= 'a') {
        running = !running;
        stop();
        delay(500);
    }
    if (!analogUpdated()) return; // one step for each new reading
    const uint16_t l = left.add(lightLeft());
    const uint16_t r = right.add(lightRight());
    setLed(1, l > r);
    setLed(4, r > l);
    if (!running) return;

    if (obstacleAhead()) {
        stop();
        return;
    }
    // Slow down the wheel on the brighter side.
    const int16_t total = l + r + 1;
    const int16_t steer = constrain((int32_t)Speed * 3 * ((int16_t)l - (int16_t)r) / total, -Speed, Speed);
    setSpeed(steer > 0 ? Speed - steer : Speed, steer < 0 ? Speed + steer : Speed);
}
