// Record the path of the robot and draw it on the PC.
//
// Press any button. The robot drives a figure of eight and records its position
// estimate every 0.6 seconds. LED 1: stored. Then draw the path with
//   python nibo_results.py chart --path --out path.svg
#include <NiboRecorder.h>
using namespace NiboBurger;

Recorder recorder;

void record()
{
    if (!recorder.due()) return;
    const Pose pose = updatePose();
    recorder.add(pose.x);
    recorder.add(pose.y);
}

void setup()
{
    begin();
}

void loop()
{
    waitForButton();
    setLed(1, false);
    delay(1000);
    resetPose();
    recorder.start(2, 600); // two values every 600 ms, 36 s in total

    const int16_t angles[] = {360, -360};
    for (int16_t angle : angles) {
        startArc(120, angle);
        while (isMoving()) record();
    }
    setLed(1, recorder.save());
}
