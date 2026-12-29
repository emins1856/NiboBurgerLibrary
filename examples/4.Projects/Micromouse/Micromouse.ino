// Explore a maze, return to the start and take the shortest known way.
//
// The robot is 126 mm wide, so the cells need at least 250 mm. Calibrate the
// drive first. Put the robot into the middle of a corner cell with the maze ahead
// and to the left. It first turns to the wall on its right and learns how that
// looks. Later it corrects its position at every wall ahead.
//
// A: explore all cells, then return. B: fast run to the goal, after exploring.
// LED 1: done, LED 4: blocked.
#include <NiboBurgerLib.h>
#include <NiboMaze.h>
using namespace NiboBurger;

const uint8_t Width = 4, Height = 4;
const uint8_t GoalX = 3, GoalY = 3;
const int16_t Cell = 250; // mm
const int16_t Closer = 35; // mm, the sensors see a near wall better

Maze<Width, Height> maze;
uint8_t x, y, facing;
uint8_t moves; // since the last correction

enum Task { Explore, Return, Run };

// Drive up to "cells" cells ahead. A wall on the way goes into the map.
bool advance(uint8_t cells)
{
    const bool seen = driveUntil(obstacleAhead, cells * Cell);
    if (!seen && driveState() != DriveDone) return false;
    const uint16_t travelled = distanceTo(x * Cell, y * Cell);
    const uint8_t passed = (travelled + Cell / 2) / Cell;
    x += maze.stepX(facing) * passed;
    y += maze.stepY(facing) * passed;
    if (passed < cells) {
        maze.setWall(x, y, facing);
        return driveDistance(passed * Cell - (int16_t)travelled); // to the middle
    }
    return driveTo(x * Cell, y * Cell);
}

// Remember the wall on the right of the start cell as an example.
bool learnWall()
{
    if (!turn(-90) || !driveDistance(Closer)) return false;
    delay(200);
    const bool learned = learnWallAhead();
    return driveDistance(-Closer) && turn(90) && learned;
}

// In the middle of a cell with a wall ahead: correct heading and position.
bool correct()
{
    if (alignToWall()) {
        moves = 0;
        // Only the wall ahead was measured. The other coordinate stays.
        const Pose pose = updatePose();
        const bool alongX = !(facing & 1);
        setPose(alongX ? x * Cell + maze.stepX(facing) * Closer : pose.x,
                alongX ? pose.y : y * Cell + maze.stepY(facing) * Closer, facing * 90);
    }
    return driveTo(x * Cell, y * Cell); // backs up to the middle
}

bool perform(Task task)
{
    for (;;) {
        maze.visit(x, y);
        if (task != Run && moves >= 2 && maze.wall(x, y, facing) && !correct()) return false;
        if (task == Explore) {
            maze.floodUnvisited();
        } else if (task == Return) {
            maze.flood(0, 0);
        } else {
            maze.flood(GoalX, GoalY);
        }
        const uint8_t way = maze.next(x, y, facing);
        if (way == NoWay) return true; // arrived, or nothing left to explore
        // Always align, since driveTo() may have corrected a sideways error.
        facing = way;
        if (!turnTo(90 * way)) return false;
        delay(100);
        // Drive through known straight parts without stopping.
        ++moves;
        if (!advance(task == Run ? maze.straight(x, y, facing) : 1)) return false;
        delay(100);
    }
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
    resetPose(); // the robot stands in the start cell
    x = y = facing = 0;
    bool ok;
    if (button == ButtonA) {
        maze.clear();
        ok = learnWall();
        resetPose();
        moves = 0;
        ok = ok && perform(Explore) && perform(Return) && turnTo(0);
    } else {
        ok = perform(Run);
    }
    setLed(ok ? 1 : 4, true);
}
