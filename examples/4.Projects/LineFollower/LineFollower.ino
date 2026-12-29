// Follow a dark line on a bright floor. Run FloorCalibration first.
// Put the robot on the line and press any button. Press again to stop.
#include <NiboBurgerLib.h>
using namespace NiboBurger;

bool running = false;

void setup()
{
    begin();
    setDriveTimeout(500); // stop if the loop below ever hangs
}

void loop()
{
    const char event = readButtonEvent();
    if (event == 'a' || event == 'b' || event == 'c') {
        running = !running;
        stop(); // also confirms a blocked wheel
    }

    if (running) {
        // One steering step. Returns false once the line is lost for good.
        running = followLine(60);
    }

    // Show where the line is.
    const bool visible = lineVisible();
    const int16_t position = linePosition();
    setLed(1, visible && position < -300);
    setLed(2, visible && position <= 300);
    setLed(3, visible && position >= -300);
    setLed(4, visible && position > 300);
}
