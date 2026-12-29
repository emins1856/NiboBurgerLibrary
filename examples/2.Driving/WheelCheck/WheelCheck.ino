// Check the encoders. LIFT THE WHEELS before switching the robot on.
//
// Put a pen mark on each wheel. A: the left wheel turns exactly ten times.
// B: the right wheel does. The mark must stop where it started. A small,
// constant error is normal. If the wheel turns far too much or too little, the
// encoder misses ticks or counts extra ones. Clean it and check its position.
#include <NiboBurgerLib.h>
using namespace NiboBurger;

const int16_t TicksPerTurn = 100; // of the wheel, with the 125:1 gearing
const uint16_t TicksPerSecond = 50;

void setup()
{
    begin();
}

void loop()
{
    const uint8_t button = waitForButton();
    if (button == ButtonA) {
        motion_move(10 * TicksPerTurn, 0, TicksPerSecond);
    } else if (button == ButtonB) {
        motion_move(0, 10 * TicksPerTurn, TicksPerSecond);
    }
    const bool ok = waitForMove();
    setLed(1, ok);
    setLed(4, !ok); // no ticks arrived: motor or encoder problem
}
