// Sprint over one metre between two strips of tape.
//
// Strips: dark, parallel, front edges exactly 1000 mm apart. Put the robot
// about 10 cm before the first one, pointing at the second. Use
// FloorCalibration first, then MotorCheck and store its result.
//
// A: 100 mm/s, C: as fast as the weaker motor allows (100 mm/s without a stored
// result of MotorCheck). LED 1: finished, LED 4: not finished.
#include <NiboRace.h>
using namespace NiboBurger;

const uint8_t RobotNumber = 1; // yours, 1 to 254
LapTimer timer(800);           // the second strip is at least 800 mm away

bool measured;

void setup()
{
    begin();
    measured = loadMotors();
    setRobotNumber(RobotNumber);
}

void loop()
{
    const uint8_t button = waitForButton();
    const MotorReport motors = motorReport();
    // Leave a reserve of 5 %, so that the controller can still steer.
    const uint16_t top = min(motors.topSpeedLeft, motors.topSpeedRight) * 95UL / 100;
    const uint16_t speed = button == ButtonA || !measured ? 100 : top;
    startCountdown();

    bool finished = false;
    timer.start();
    startDistance(1300, speed);
    while (isMoving() && !finished) {
        finished = timer.update();
    }
    stop();
    if (finished) {
        // The wheels measured this distance. It should be 1000 mm.
        saveResult(CourseSprint, timer.last(), (int16_t)timer.lapDistance() - 1000);
    }
    setLed(1, finished);
    setLed(4, !finished);
}
