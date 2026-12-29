/* Navigation with the position estimate. BSD licence, see LICENSE. */
#include "NiboBurgerLib.h"
#include "NiboDetail.h"

using namespace NiboBurger;

namespace {

constexpr uint8_t Close = 8; // mm, about the accuracy of a stop

int16_t wrap(int16_t degrees)
{
    while (degrees > 180) degrees -= 360;
    while (degrees < -180) degrees += 360;
    return degrees;
}

// Limited, so that the sum of two squares fits into 32 bits.
int16_t difference(int16_t a, int16_t b)
{
    return constrain((int32_t)a - b, -30000, 30000);
}

int16_t directionOf(int16_t dx, int16_t dy)
{
    const uint16_t ax = abs(dx), ay = abs(dy);
    const uint16_t longer = max(ax, ay), shorter = min(ax, ay);
    if (!longer) return 0;
    // atan(z) in degrees is close to z * (45 + 15.64 * (1 - z)). Error below 0.3.
    const uint16_t z = ((uint32_t)shorter << 8) / longer;
    int16_t angle = (z * (11520UL + ((4004UL * (256 - z)) >> 8)) + 32768UL) >> 16;
    if (ay > ax) angle = 90 - angle;
    if (dx < 0) angle = 180 - angle;
    return dy < 0 ? -angle : angle;
}

uint16_t squareRoot(uint32_t value)
{
    uint16_t root = 0;
    for (uint16_t bit = 0x8000; bit; bit >>= 1) {
        const uint16_t trial = root | bit;
        if ((uint32_t)trial * trial <= value) root = trial;
    }
    return root;
}

struct Target {
    uint16_t distance;
    int16_t angle; // relative to the robot, + is left
};

Target locate(int16_t x, int16_t y)
{
    const Pose pose = updatePose();
    const int16_t dx = difference(x, pose.x), dy = difference(y, pose.y);
    Target target;
    target.distance = squareRoot((int32_t)dx * dx + (int32_t)dy * dy);
    target.angle = wrap(directionOf(dx, dy) - pose.heading);
    return target;
}

enum Progress : uint8_t { Going, Reached, Failed };

// One steering step. The last point is approached slowly.
Progress approach(int16_t x, int16_t y, int16_t speed, uint8_t radius, bool last)
{
    static bool spinning;
    const DriveState state = driveState();
    if (state == DriveStalled || state == DriveTimeout) return Failed;

    const Target target = locate(x, y);
    const uint16_t angle = abs(target.angle);
    // Close to the point the direction is unreliable, so do not circle it.
    if (target.distance <= radius || (target.distance < 15 && angle > 60)) return Reached;

    if (last && target.distance < 100) {
        speed = min(speed, (int16_t)(25 + target.distance / 2));
    }
    // Turn on the spot towards a point beside or behind the robot.
    if (angle > 70) spinning = true;
    if (angle < 20 || state != DriveSpeed) spinning = angle > 70;
    if (spinning) {
        const int16_t rate = min(speed, DefaultTurnSpeed);
        setSpeed(target.angle > 0 ? -rate : rate, target.angle > 0 ? rate : -rate);
        return Going;
    }
    const int16_t inner = angle < 50 ? speed - (int32_t)speed * angle / 50 : 0;
    setSpeed(target.angle > 0 ? inner : speed, target.angle > 0 ? speed : inner);
    return Going;
}

// Clears the result of an earlier movement, which would end the new one.
void prepare()
{
    if (driveState() != DriveSpeed) stopMotors();
}

} // namespace

int16_t NiboBurger::headingTo(int16_t x, int16_t y)
{
    const Pose pose = updatePose();
    return directionOf(difference(x, pose.x), difference(y, pose.y));
}

uint16_t NiboBurger::distanceTo(int16_t x, int16_t y)
{
    return locate(x, y).distance;
}

bool NiboBurger::turnTo(int16_t heading, int16_t speed)
{
    return turn(wrap(heading % 360 - updatePose().heading), speed);
}

bool NiboBurger::driveTo(int16_t x, int16_t y, int16_t speed)
{
    for (uint8_t attempt = 0; attempt < 3; ++attempt) {
        const Target target = locate(x, y);
        if (target.distance <= Close) return true;
        int16_t angle = target.angle, distance = target.distance;
        if (distance < 60 && abs(angle) > 90) { // just passed it, so back up
            angle = wrap(angle + 180);
            distance = -distance;
        }
        if (!turn(angle) || !driveDistance(distance, speed)) return false;
        detail::pause(100); // the wheels come to rest
    }
    return distanceTo(x, y) <= 2 * Close;
}

bool NiboBurger::steerTo(int16_t x, int16_t y, int16_t speed)
{
    if (approach(x, y, speed, Close, true) == Going) return true;
    stop();
    return false;
}

bool NiboBurger::drivePath(const Waypoint *points, uint8_t count, int16_t speed)
{
    prepare();
    for (uint8_t i = 0; i < count; ++i) {
        const bool last = i + 1 == count;
        Progress progress;
        // Cut the corners a little, so that the robot does not stop there.
        while ((progress = approach(points[i].x, points[i].y, speed, last ? Close : 40, last)) == Going) {
            yield();
        }
        if (progress == Failed) return false;
    }
    detail::halt();
    return true;
}

bool NiboBurger::navigateTo(int16_t x, int16_t y, int16_t speed)
{
    prepare();
    int8_t side = 0;
    uint16_t nearest = UINT16_MAX;
    uint8_t detours = 0;
    for (;;) {
        const Progress progress = approach(x, y, speed, Close, true);
        const uint8_t found = progress == Going ? obstacles() : 0;
        if (progress == Reached) {
            detail::halt();
            return true;
        }
        if (progress == Failed || (found && obstacleAhead())) {
            // A blocked wheel counts as an obstacle that the sensors missed.
            if (driveState() == DriveTimeout) return false;
            detail::halt();
            const uint16_t distance = distanceTo(x, y);
            if (distance + 50 < nearest) { // progress since the last obstacle
                nearest = distance;
                detours = 0;
                side = irLeft() > irRight() ? -1 : 1;
            }
            if (++detours > 8) return false;
            // Back off, turn away and pass the obstacle. Keep to one side.
            if (!driveDistance(-40) || !turn(side * 60)) return false;
            driveUntil(obstacleAhead, 180, speed);
            if (driveState() == DriveTimeout) return false;
            prepare();
        }
        yield();
    }
}
