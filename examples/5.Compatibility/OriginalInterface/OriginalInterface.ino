// Sketches written for the original NIBOburger library keep working.
// Obstacle avoidance in the style of the original tutorial. It starts after a
// button was pressed, so the robot does not drive off the desk after the upload.
#include <NIBOburger.h>

void setup()
{
    NIBOburger.begin();
    while (!NIBOburger.getKeyChar()) {
    }
    delay(1000);
}

void loop()
{
    NIBOburger.waitAnalogUpdate();
    NIBOburger.checkVoltage(); // stops and blinks SOS when batteries are low

    const bool left = max(SensorFLL.get(), SensorFL.get()) > 15;
    const bool right = max(SensorFRR.get(), SensorFR.get()) > 15;
    NIBOburger.setLed(LED2, left);
    NIBOburger.setLed(LED3, right);

    if (left && right) {
        Engine.setSpeed(0, 0);
    } else if (left) {
        Engine.setSpeed(+20, -20);
    } else if (right) {
        Engine.setSpeed(-20, +20);
    } else {
        Engine.setSpeed(+25, +25);
    }
}
