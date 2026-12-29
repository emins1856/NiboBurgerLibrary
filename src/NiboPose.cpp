/* Position estimate from the wheel encoders. BSD licence, see LICENSE. */
#include "NiboBurgerLib.h"
#include "NiboDetail.h"
#include <avr/pgmspace.h>
#include <util/atomic.h>

using namespace NiboBurger::detail;

extern "C" {
extern volatile int16_t odometry_left;
extern volatile int16_t odometry_right;
}

namespace {

int16_t lastLeft, lastRight; // free-running counters at the last update
int16_t turnTicks;           // right minus left, within one full turn
int32_t xSum, ySum;          // (left + right ticks) * 16384

// Sine with 65536 steps per turn, scaled to 16384.
int16_t sine(uint16_t angle)
{
    static const int16_t quarter[] PROGMEM = {
        0, 1606, 3196, 4756, 6270, 7723, 9102, 10394, 11585,
        12665, 13623, 14449, 15137, 15679, 16069, 16305, 16384, 16305
    };
    const bool negative = angle & 0x8000;
    uint16_t phase = angle & 0x7fff;
    if (phase > 0x4000) {
        phase = 0x8000 - phase;
    }
    const uint8_t index = phase >> 10;
    const uint16_t fraction = phase & 0x3ff;
    const int16_t low = pgm_read_word(&quarter[index]);
    const int16_t high = pgm_read_word(&quarter[index + 1]);
    const int16_t value = low + (int16_t)(((int32_t)(high - low) * fraction) >> 10);
    return negative ? -value : value;
}

int16_t sumToMm(int32_t sum)
{
    // Two wheels and 16384 per unit. Keep an eighth of a tick.
    return (sum >> 12) * 1000 / (8L * ticksPerMeter);
}

// The drive interrupt must not run at the same time. Encoder interrupts may.
void advance(uint8_t minimum)
{
    int16_t left, right;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        left = odometry_left;
        right = odometry_right;
    }
    const int16_t stepLeft = (int16_t)((uint16_t)left - (uint16_t)lastLeft);
    const int16_t stepRight = (int16_t)((uint16_t)right - (uint16_t)lastRight);
    if ((uint16_t)(abs(stepLeft) + abs(stepRight)) < minimum) {
        return;
    }
    lastLeft = left;
    lastRight = right;

    // Travel along the average heading of this short step.
    const int16_t change = stepRight - stepLeft;
    const uint16_t angle = (2L * turnTicks + change) * 32768L / (int16_t)ticksPerTurn;
    const int16_t travel = stepLeft + stepRight;
    if (travel) {
        xSum += (int32_t)travel * sine(angle + 0x4000);
        ySum += (int32_t)travel * sine(angle);
    }

    turnTicks += change;
    const int16_t fullTurn = ticksPerTurn;
    if (turnTicks >= fullTurn / 2) {
        turnTicks -= fullTurn;
    } else if (turnTicks < -(fullTurn / 2)) {
        turnTicks += fullTurn;
    }
}

// Runs in the drive interrupt. Four ticks are at most 6 mm or 3 degrees.
void track()
{
    advance(4);
}

} // namespace

void NiboBurger::resetPose()
{
    beginDrive();
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        lastLeft = odometry_left;
        lastRight = odometry_right;
        turnTicks = 0;
        xSum = 0;
        ySum = 0;
        motion_hook = track;
    }
}

void NiboBurger::setPose(int16_t x, int16_t y, int16_t heading)
{
    resetPose();
    heading %= 360;
    if (heading >= 180) heading -= 360;
    if (heading < -180) heading += 360;
    // The inverse of sumToMm() and of the heading below.
    const int32_t newX = (int32_t)x * (int32_t)(ticksPerMeter * 32768UL / 1000);
    const int32_t newY = (int32_t)y * (int32_t)(ticksPerMeter * 32768UL / 1000);
    const int16_t ticks = scale(heading, ticksPerTurn, 360);
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        xSum = newX;
        ySum = newY;
        turnTicks = ticks;
    }
}

NiboBurger::Pose NiboBurger::updatePose()
{
    if (!motion_hook) {
        resetPose();
    }
    int32_t x, y;
    int16_t ticks;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        advance(1);
        x = xSum;
        y = ySum;
        ticks = turnTicks;
    }
    Pose pose;
    pose.x = sumToMm(x);
    pose.y = sumToMm(y);
    pose.heading = scale(ticks, 360, ticksPerTurn);
    return pose;
}
