// Record what the robot measures while it drives, and look at it on a PC.
//
// The robot follows a line for 6 s and records the line position and the
// distance driven, ten times per second. Run FloorCalibration first.
// A: start. LED 4: driving. LED 1: saved.
//
// Then connect the USB cable and run on the PC:
//   python nibo_results.py recording --out line.csv
// The file opens in any spreadsheet program. Draw a diagram, change the gain
// of followLine() below, and compare.
#include <NiboRecorder.h>
using namespace NiboBurger;

Recorder recorder;

void setup()
{
    begin();
}

void loop()
{
    waitForButton();
    delay(1000);
    setLeds(false, false, false, true);

    int16_t left, right;
    readTicks(left, right, true); // start counting at zero
    recorder.start(2, 100);       // two values every 100 ms
    while (!recorder.full() && followLine(70, 120)) {
        if (recorder.due()) {
            readTicks(left, right);
            recorder.add(linePosition());
            recorder.add((left + right) / 2);
        }
    }
    stop();

    setLeds(recorder.save(), false, false, false);
}
