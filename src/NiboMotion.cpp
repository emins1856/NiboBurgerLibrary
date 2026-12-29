/* Movements in millimetres and degrees. BSD licence, see LICENSE. */
#include "NiboBurgerLib.h"
#include "NiboDetail.h"

using namespace NiboBurger::detail;

uint16_t NiboBurger::detail::ticksPerMeter = TICKS_PER_METER;
uint16_t NiboBurger::detail::ticksPerTurn = TICKS_PER_TURN;

int16_t NiboBurger::detail::scale(int32_t value, uint16_t multiplier, uint16_t divisor)
{
    const bool negative = value < 0;
    uint32_t result = negative ? -value : value;
    result = (result * multiplier + divisor / 2) / divisor;
    if (result > INT16_MAX) {
        result = INT16_MAX;
    }
    return negative ? -(int16_t)result : (int16_t)result;
}

void NiboBurger::detail::pause(uint16_t ms)
{
    const uint16_t start = millis();
    while ((uint16_t)((uint16_t)millis() - start) < ms) {
        yield();
    }
}

bool NiboBurger::detail::paused(uint16_t &last)
{
    const uint16_t now = millis() >> 8; // steps of 0.26 s, repeats after 4.6 hours
    const bool result = (uint16_t)(now - last) > 4;
    last = now;
    return result;
}

void NiboBurger::detail::halt()
{
    stop();
    while (driveState() == DriveSpeed) {
        yield();
    }
}

int16_t NiboBurger::detail::toTicks(int16_t mm)
{
    return scale(mm, ticksPerMeter, 1000);
}

namespace {

// Right minus left ticks for an angle.
int32_t turnDifference(int16_t degrees)
{
    return scale(degrees, ticksPerTurn, 360);
}

uint16_t moveSpeed(int16_t speed)
{
    return abs(toTicks(speed));
}

} // namespace

void NiboBurger::setSpeed(int16_t left, int16_t right)
{
    beginDrive();
    motion_speed(toTicks(left), toTicks(right));
}

void NiboBurger::stop()
{
    // A finished or idle drive has nothing to slow down.
    if (motion_state() == MOTION_SPEED || motion_state() == MOTION_MOVE) {
        motion_speed(0, 0);
    } else {
        motion_off();
    }
}

void NiboBurger::startDistance(int16_t mm, int16_t speed)
{
    beginDrive();
    const int16_t ticks = toTicks(mm);
    motion_move(ticks, ticks, moveSpeed(speed));
}

void NiboBurger::startTurn(int16_t degrees, int16_t speed)
{
    beginDrive();
    // The wheels share the difference. If it is odd, one turns a tick more.
    const int32_t both = turnDifference(degrees);
    const int16_t left = both / 2;
    motion_move(-left, both - left, moveSpeed(speed));
}

void NiboBurger::startArc(int16_t radius, int16_t degrees, int16_t speed)
{
    beginDrive();
    // Positive degrees turn left around a centre "radius" mm to the left.
    // Negative degrees curve right. A negative radius drives backward.
    const int32_t both = turnDifference(degrees);
    const int16_t left = both / 2;
    // One radian is 57.3 degrees. The limits only keep absurd values in range.
    const int16_t angle = abs(constrain(degrees, -3600, 3600));
    const int32_t length = constrain((int32_t)radius * angle * 10 / 573, -100000, 100000);
    const int16_t centre = constrain(scale(length, ticksPerMeter, 1000), -16000, 16000);
    motion_move(centre - left, centre + (both - left), moveSpeed(speed));
}

bool NiboBurger::isMoving()
{
    return motion_state() == MOTION_MOVE;
}

bool NiboBurger::waitForMove()
{
    while (isMoving()) {
        yield();
    }
    return motion_state() == MOTION_DONE;
}

bool NiboBurger::driveDistance(int16_t mm, int16_t speed)
{
    startDistance(mm, speed);
    return waitForMove();
}

bool NiboBurger::turn(int16_t degrees, int16_t speed)
{
    startTurn(degrees, speed);
    return waitForMove();
}

bool NiboBurger::driveArc(int16_t radius, int16_t degrees, int16_t speed)
{
    startArc(radius, degrees, speed);
    return waitForMove();
}

bool NiboBurger::driveUntil(bool (*condition)(), int16_t maximum, int16_t speed)
{
    if (condition()) {
        halt();
        return true;
    }
    startDistance(maximum, speed);
    while (isMoving()) {
        yield();
        if (condition()) {
            halt();
            return true;
        }
    }
    return false;
}

NiboBurger::DriveState NiboBurger::driveState()
{
    return static_cast<DriveState>(motion_state());
}

void NiboBurger::setAcceleration(uint16_t acceleration)
{
    motion_set_acceleration((uint32_t)acceleration * ticksPerMeter / 1000);
}

void NiboBurger::setDriveTimeout(uint16_t ms)
{
    motion_set_timeout(ms);
}

bool NiboBurger::setDriveCalibration(uint16_t metre, uint16_t fullTurn)
{
    // Reject empty or damaged values, such as those from an erased EEPROM.
    if (metre < 100 || metre > 5000 || fullTurn < 100 || fullTurn > 5000) {
        return false;
    }
    ticksPerMeter = metre;
    ticksPerTurn = fullTurn;
    return true;
}
