// Drive back and forth between two obstacles, written as a state machine.
//
// Put the robot between two walls or boxes and press any button. Any button stops
// it again. It also stops when the battery is low or a wheel is blocked.
// LEDs: 1 driving, 2 turning, 3 looking, 4 battery low or blocked.
#include <NiboBehavior.h>
#include <NiboBurgerLib.h>
using namespace NiboBurger;

enum : uint8_t { Ready, Drive, Look, Turn, Problem };
StateMachine robot(Ready);

void setup()
{
    begin();
}

void loop()
{
    const char event = readButtonEvent();
    if (event == 'a' || event == 'b' || event == 'c') {
        robot.go(robot.state() == Ready || robot.state() == Problem ? Drive : Ready);
    }

    const bool entered = robot.entered(); // true once after every change
    if (entered) {
        setLeds(robot.state() == Drive, robot.state() == Turn, robot.state() == Look, robot.state() == Problem);
    }

    switch (robot.state()) {
    case Ready:
    case Problem:
        if (entered) stop();
        break;
    case Drive:
        if (entered) setSpeed(80);
        if (obstacleAhead()) robot.go(Look);
        if (driveState() == DriveStalled || batteryBelow(3700)) robot.go(Problem);
        break;
    case Look: // maybe somebody only walked past
        if (entered) stop();
        if (robot.time() > 1000) robot.go(obstacleAhead() ? Turn : Drive);
        break;
    case Turn:
        if (entered) startTurn(180);
        if (!isMoving()) robot.go(driveState() == DriveDone ? Drive : Problem);
        break;
    }
}
