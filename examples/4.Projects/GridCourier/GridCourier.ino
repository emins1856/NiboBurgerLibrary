// Deliver along a grid of black tape and find a way around blocked lines.
//
// Grid: up to 5 x 5 lines, 250 mm apart. All tapes extend 50 mm beyond the
// outer crossings, so that every crossing has four arms. Calibrate the floor
// sensors with FloorCalibration first.
//
// C: once per robot. Put it 50 to 100 mm in front of a single line, pointing at
//    it. The robot measures its sensor position and stores it.
// A: put the robot on the first crossing, looking along x. It drives to the
//    target and returns.
// LED 1: arrived, LED 2: back again, LED 4: failed.
#include <NiboBurgerLib.h>
#include <NiboMaze.h>
using namespace NiboBurger;

const uint8_t Size = 5;
const uint8_t TargetX = 3, TargetY = 2;

Maze<Size, Size> grid; // blocked lines are the walls
uint8_t x, y, facing;

bool face(uint8_t direction)
{
    const uint8_t quarters = (direction - facing) & 3;
    facing = direction;
    return quarters == 0 || turnToLine(quarters == 3 ? -90 : quarters * 90);
}

bool goTo(uint8_t targetX, uint8_t targetY)
{
    while (x != targetX || y != targetY) {
        grid.flood(targetX, targetY);
        const uint8_t way = grid.next(x, y, facing);
        if (way == NoWay || !face(way)) return false;

        const Pose crossing = updatePose();
        if (followToCrossing(DefaultSpeed, obstacleAhead)) {
            x += grid.stepX(facing);
            y += grid.stepY(facing);
        } else if (obstacleAhead()) {
            // Remember the blocked line and reverse to the crossing.
            grid.setWall(x, y, facing);
            if (!driveDistance(-(int16_t)distanceTo(crossing.x, crossing.y))) return false;
        } else {
            return false; // line lost, wheel blocked or not calibrated
        }
    }
    return true;
}

void setup()
{
    begin();
}

void loop()
{
    const uint8_t button = waitForButton();
    delay(1000);
    setLeds(false, false, false, false);
    if (button == ButtonC) {
        const bool ok = calibrateCrossing() && saveCrossingOffset();
        setLed(ok ? 1 : 4, true);
        return;
    }
    grid.clear();
    x = y = facing = 0;
    const bool there = goTo(TargetX, TargetY);
    setLed(1, there);
    delay(1000);
    const bool back = there && goTo(0, 0) && face(0);
    setLed(2, back);
    setLed(4, !back);
}
