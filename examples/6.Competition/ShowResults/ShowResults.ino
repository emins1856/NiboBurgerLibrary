// Show stored results without a computer.
//
// A: best sprint, B: best line lap, C: the newest result of any course.
// Shows the time in tenths of a second, digit by digit, each as a binary
// number. All LEDs flash if there is no result.
//
// To copy all results to a PC, use tools/nibo_results.py.
#include <NiboDiagnostics.h>
#include <NiboRace.h>
using namespace NiboBurger;

void setup()
{
    begin();
}

void loop()
{
    const uint8_t button = waitForButton();
    unsigned long time = 0;
    Result newest;
    if (button == ButtonA) {
        time = bestResult(CourseSprint);
    } else if (button == ButtonB) {
        time = bestResult(CourseLine);
    } else if (readResult(0, newest)) {
        time = newest.time * 10UL;
    }
    delay(500);
    if (time) {
        showDigits(time / 100);
    } else {
        setLeds(true, true, true, true);
        delay(300);
        setLeds(false, false, false, false);
    }
}
