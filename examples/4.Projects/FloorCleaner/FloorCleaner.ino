// Visit the free places of a room once, like a cleaning robot.
//
// The robot divides the floor into squares. It always drives to the nearest one
// that it has not visited, and marks squares with obstacles on its map. Put it
// into a corner, its centre 9 cm from both walls, facing along one of them.
// The room extends ahead and to the left. Obstacles must be at least 5 cm high.
// It first learns how the wall on its right looks, and later corrects its position
// at the outer walls. Without walls it still works, but less accurately.
//
// Any button: start, or stop. LEDs during the drive: how much of the area is
// done. All four LEDs blink once at the end, then the robot returns to the start.
#include <NiboBurgerLib.h>
#include <NiboMaze.h>
using namespace NiboBurger;

const uint8_t Width = 9, Height = 6; // squares, at most 200 in total
const int16_t Cell = 150;            // mm, the robot is 126 mm wide

Maze<Width, Height> room;
uint8_t x, y, facing;
uint8_t moves; // since the last correction

bool stopRequested()
{
    return buttons() & (ButtonA | ButtonB | ButtonC);
}

bool blockedOrStopped()
{
    return obstacleAhead() || stopRequested();
}

// True if there is an outer wall next to the robot in this direction.
bool outerWall(uint8_t way)
{
    return way == 0 ? x == Width - 1 : way == 1 ? y == Height - 1 : way == 2 ? x == 0 : y == 0;
}

// Correct heading and position at an outer wall. Every turn makes the heading a
// little less accurate, so after some moves also turn to a wall at the side.
void correct()
{
    ++moves;
    for (uint8_t i = 0; i < 4 && moves >= 4 && !outerWall(facing); ++i) facing = (facing + 1) & 3;
    if (!outerWall(facing) || !turnTo(facing * 90) || !alignToWall()) return;
    moves = 0;
    const bool alongX = !(facing & 1);
    const Pose pose = updatePose();
    const int16_t wantedX = x * Cell, wantedY = y * Cell;
    // A wall somewhere else only shows the direction.
    const bool expected = abs(alongX ? pose.x - wantedX : pose.y - wantedY) < Cell / 2;
    setPose(expected && alongX ? wantedX : pose.x, expected && !alongX ? wantedY : pose.y, facing * 90);
}

// Drive to the middle of the next square. If something is there, go back.
bool enterNext()
{
    const uint8_t oldX = x, oldY = y;
    x += room.stepX(facing);
    y += room.stepY(facing);
    const bool seen = driveUntil(blockedOrStopped, Cell);
    if (stopRequested()) return false;
    bool blocked = driveState() == DriveStalled; // the sensors missed it
    // The sensors see an outer wall shortly before the middle. That is fine.
    if (seen && distanceTo(x * Cell, y * Cell) > (outerWall(facing) ? 75 : 45)) blocked = true;
    if (!blocked) {
        if (driveTo(x * Cell, y * Cell)) return true;
        if (driveState() != DriveStalled) return false;
    }
    room.block(x, y);
    x = oldX;
    y = oldY;
    const uint16_t back = distanceTo(x * Cell, y * Cell);
    return back < 15 || driveDistance(-(int16_t)back);
}

void showProgress()
{
    uint8_t done = 0;
    for (uint8_t i = 0; i < Width; ++i) {
        for (uint8_t j = 0; j < Height; ++j) {
            if (room.visited(i, j)) ++done;
        }
    }
    showLevel(done, Width * Height);
}

// Follow the map until there is nothing left to do. False after a problem.
bool work(bool cleaning)
{
    for (;;) {
        room.visit(x, y);
        if (cleaning) {
            showProgress();
            room.floodUnvisited();
        } else {
            room.flood(0, 0);
        }
        const uint8_t way = room.next(x, y, facing);
        if (way == NoWay) return cleaning || (x == 0 && y == 0);
        facing = way;
        if (!turnTo(90 * way) || !enterNext()) return false;
        correct();
    }
}

void setup()
{
    begin();
}

void loop()
{
    waitForButton();
    delay(1000);
    room.clear();
    x = y = facing = moves = 0;
    turn(-90);
    delay(200);
    learnWallAhead();
    turn(90);
    resetPose();
    bool ok = work(true);
    if (ok) {
        setLeds(true, true, true, true);
        delay(500);
        setLeds(false, false, false, false);
        ok = work(false);
    }
    stop();
    setLeds(ok, false, false, !ok); // LED 1: done, LED 4: stopped
}
