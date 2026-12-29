// A line follower whose numbers can be changed without a PC.
//
// Run FloorCalibration first. A: start or stop. B: change the settings:
//   LED 1 blinks: speed, 30 to 180 mm/s in steps of 10
//   LED 2 blinks: steering, 40 to 340 percent in steps of 20
// The LEDs then show the step from 0 to 15 as a binary number. B: less, C: more,
// A: next one. After the last one they are stored.
#include <NiboSettings.h>
using namespace NiboBurger;

Setting list[] = {
    {30, 10, 3}, // lowest value, size of a step, step at the beginning
    {40, 20, 4},
};
Settings settings(list, 1); // 1 is the number of this sketch

bool running = false;

void setup()
{
    begin();
    settings.load();
    setDriveTimeout(500);
}

void loop()
{
    const char event = readButtonEvent();
    if (event == 'a') {
        running = !running;
        stop();
    } else if (event == 'b') {
        running = false;
        settings.edit();
    }
    if (running) running = followLine(list[0].value(), list[1].value());
}
