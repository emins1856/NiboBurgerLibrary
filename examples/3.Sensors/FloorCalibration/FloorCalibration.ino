// Teach the floor sensors black and white. Do this once per robot.
//
// 1. Put all three floor sensors on black and press A.
// 2. Put all three floor sensors on white and press B.
// 3. Press C to store the calibration permanently.
// All LEDs flash if black and white look almost the same. Then check that the
// colour sensors are in the three floor slots, and start again.
// The LEDs then show the result: LED 1 black, LED 4 white.
#include <NiboBurgerLib.h>
using namespace NiboBurger;

void confirm(uint8_t led)
{
    for (uint8_t i = 0; i < 6; ++i) {
        toggleLed(led);
        delay(100);
    }
}

void warn()
{
    for (uint8_t i = 0; i < 6; ++i) {
        const bool on = i % 2 == 0;
        setLeds(on, on, on, on);
        delay(300);
    }
}

void setup()
{
    beginLeds();
    beginSurface();
}

void loop()
{
    switch (readButtonEvent()) {
    case 'a':
        calibrateBlack();
        confirm(1);
        break;
    case 'b':
        if (calibrateWhite()) {
            confirm(2);
        } else {
            warn();
        }
        break;
    case 'c':
        if (saveCalibration()) { // replaces the stored calibration
            confirm(3);
        } else {
            warn();
        }
        break;
    }

    const Color color = detectColor();
    setLed(1, color == ColorBlack);
    setLed(4, color == ColorWhite);
}
