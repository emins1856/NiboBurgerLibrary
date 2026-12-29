// One sketch, three behaviours. The button chooses, any button ends it.
//   A: follow a line   B: avoid obstacles   C: drive a figure of eight
#include <NiboBurgerLib.h>
using namespace NiboBurger;

enum Mode { Waiting, Line, Explore, Eight };
Mode mode = Waiting;
uint8_t part;

void waiting()
{
    // A light runs across the LEDs until a behaviour is chosen.
    const uint8_t led = millis() / 150 % 4 + 1;
    setLeds(led == 1, led == 2, led == 3, led == 4);
}

void line()
{
    if (!followLine()) mode = Waiting;
}

void explore()
{
    const uint8_t found = obstacles();
    if (found) {
        // Turn away from the side with the stronger echo.
        const int16_t side = irLeft() > irRight() ? 60 : -60;
        setSpeed(side, -side);
    } else {
        setSpeed(70);
    }
    if (driveState() == DriveStalled) mode = Waiting;
}

void eight()
{
    if (isMoving()) return;
    if (driveState() == DriveStalled || part == 2) {
        mode = Waiting;
        return;
    }
    startArc(120, part == 0 ? 360 : -360);
    ++part;
}

void setup()
{
    begin();
}

void loop()
{
    const char event = readButtonEvent();
    if (event >= 'a' && event <= 'c') {
        if (mode != Waiting) {
            stop();
            mode = Waiting;
        } else {
            mode = event == 'a' ? Line : event == 'b' ? Explore : Eight;
            part = 0;
            stopMotors(); // clears the result of an earlier movement
            setLeds(false, false, false, false);
            showNumber(mode);
            delay(500);
        }
    }

    switch (mode) {
    case Waiting: waiting(); break;
    case Line:    line(); break;
    case Explore: explore(); break;
    case Eight:   eight(); break;
    }
}
