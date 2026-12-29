// Race on a closed line and store the best lap.
//
// Track: a dark line on a bright floor, with a strip of the same tape across it
// as start and finish. Use FloorCalibration first and set your robot number.
// Put the robot on the line, about 10 cm before the strip.
//
// A: 60 % power, B: 80 %, C: 100 %. After the countdown it drives three laps.
// During the race LED 1 changes with every lap. LED 4: line lost.
#include <NiboRace.h>
using namespace NiboBurger;

const uint8_t RobotNumber = 1; // yours, 1 to 254
const uint8_t Laps = 3;

LineRacer racer(SportProfile);

void setup()
{
    begin();
    setDriveTimeout(500); // stop if the loop below ever hangs
    setRobotNumber(RobotNumber);
}

void loop()
{
    const uint8_t button = waitForButton();
    racer.setProfile(button == ButtonA ? CarefulProfile
                     : button == ButtonB ? SportProfile : FastProfile);
    startCountdown();

    racer.start();
    while (racer.run() && racer.timer.laps() < Laps) {
        if (racer.lapCompleted()) toggleLed(1);
    }
    stop();

    // The error of the odometry on a closed track goes into the result, too.
    const uint8_t laps = racer.timer.laps();
    if (laps) {
        saveResult(CourseLine, racer.timer.best(), abs(racer.timer.lapTurn()) - 360);
    }
    setLed(4, laps < Laps);
}
