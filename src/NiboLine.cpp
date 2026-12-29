/* Line detection and following. BSD licence, see LICENSE. */
#include "NiboBurgerLib.h"
#include "NiboDetail.h"

extern "C" {
extern volatile uint8_t analog_sample_id;
}

namespace {

constexpr uint16_t White = 1023;
constexpr uint16_t Noise = 100;        // ignore slightly grey floor
constexpr uint16_t LineDarkness = 400;
constexpr uint16_t DarkMs = 1500;      // longest time on a dark area
constexpr uint8_t Beside = 150;        // average line position at a corner
constexpr uint8_t MemorySteps = 8;     // of 3 mm
constexpr uint8_t GapLength = 60;      // mm
constexpr uint8_t TurnDegrees = 106;

// No light returns when the robot is lifted or at a table edge. A line also
// covers all sensors, but only for a moment while the robot crosses it.
bool allDark()
{
    return surface_get(SURFACE_L) < White - Noise - LineDarkness &&
           surface_get(SURFACE_C) < White - Noise - LineDarkness &&
           surface_get(SURFACE_R) < White - Noise - LineDarkness;
}

// 0 on the bright floor, up to 923 on black.
uint16_t darkness(uint8_t sensor)
{
    const uint16_t brightness = surface_get(sensor);
    return brightness < White - Noise ? White - Noise - brightness : 0;
}

} // namespace

bool NiboBurger::lineVisible()
{
    return darkness(SURFACE_L) > LineDarkness || darkness(SURFACE_C) > LineDarkness ||
           darkness(SURFACE_R) > LineDarkness;
}

// A thin line between two sensors darkens both a little. While following a line
// that is enough, elsewhere it might just be a grey floor.
bool NiboBurger::detail::lineBelow()
{
    const uint16_t centre = darkness(SURFACE_C);
    return lineVisible() || darkness(SURFACE_L) + centre > LineDarkness ||
           centre + darkness(SURFACE_R) > LineDarkness;
}

int16_t NiboBurger::linePosition()
{
    const uint16_t left = darkness(SURFACE_L);
    const uint16_t centre = darkness(SURFACE_C);
    const uint16_t right = darkness(SURFACE_R);
    const uint16_t total = left + centre + right;
    return total ? ((int32_t)right - left) * 1000 / total : 0;
}

/*
 * What to do without a line. If one side was dark over the last centimetres, there
 * is probably a corner: turn on the spot to that side, because the sensors then
 * stay close to the corner, and then to the other side. Otherwise the line has a
 * gap or ends: go straight on for a moment. A larger angle than TurnDegrees would
 * lead back along the same line.
 */
void NiboBurger::detail::LineSearch::found(int16_t position)
{
    action = Found;
    int16_t left, right;
    readTicks(left, right);
    const uint8_t now = (uint8_t)left + (uint8_t)right;
    // Average over distance, not over time. Four ticks of both wheels are 3 mm.
    if ((uint8_t)(now - last) < 4) return;
    last = now;
    average += (position - average) / 8;
    // At the tip of a sharp corner the other side also gets dark for a moment.
    if (abs(average) >= Beside) {
        side = average > 0 ? 1 : -1;
        remember = MemorySteps;
    } else if (remember) {
        --remember;
    } else {
        side = 0;
    }
}

NiboBurger::detail::LineSearch::Action NiboBurger::detail::LineSearch::next(int16_t speed)
{
    int16_t left, right;
    readTicks(left, right);
    const bool rightFirst = side > 0;
    // Ticks turned towards the first side, or the distance of both wheels.
    const int16_t turned = rightFirst ? (uint16_t)left - (uint16_t)right : (uint16_t)right - (uint16_t)left;
    const int16_t way = (uint16_t)left + (uint16_t)right;
    const int16_t limit = (uint32_t)ticksPerTurn * TurnDegrees / 360;
    if (action == Found) {
        action = side ? First : Ahead;
        start = action == Ahead ? way : turned;
    }
    const int16_t angle = (uint16_t)turned - (uint16_t)start;
    if (action == First && angle > limit) action = Second;
    if (action == Second && angle < -limit) action = Back;
    if (action == Back && angle >= 0) {
        action = Ahead;
        start = way;
    }
    if (action == Ahead) {
        const int16_t passed = (uint16_t)way - (uint16_t)start;
        if (passed > (int32_t)ticksPerMeter * (2 * GapLength) / 1000) action = Lost;
    }
    if (action == Ahead || action == Lost) {
        average = side = 0;
    } else {
        const int16_t wheel = constrain(speed, 30, 70);
        const bool right = rightFirst == (action != Second);
        setSpeed(right ? wheel : -wheel, right ? -wheel : wheel);
    }
    return action;
}

bool NiboBurger::followLine(int16_t speed, uint8_t gainPercent)
{
    static detail::LineSearch search;
    static uint16_t lastSeen;
    static uint16_t lastUpdate;
    static int16_t lastPosition;
    static int16_t lastSpeed, lastInner, lastOuter;
    static uint8_t lastSample, lastGain;

    const DriveState state = driveState();
    if (state == DriveStalled) {
        return false; // stays off until stop() or another command
    }
    // The readings change about every 8 ms, but loop() runs much more often.
    const uint8_t sample = analog_sample_id;
    if (sample != lastSample || speed != lastSpeed || gainPercent != lastGain || state != DriveSpeed ||
        search.active()) {
        lastSample = sample;
        lastSpeed = speed;
        lastGain = gainPercent;
        const uint16_t now = millis();
        const bool fresh = detail::paused(lastUpdate) || state != DriveSpeed;
        if (fresh) search.reset();
        if (!detail::lineBelow()) {
            if (state != DriveSpeed) return false; // nothing to follow
            const auto action = search.next(speed);
            if (action == detail::LineSearch::Lost) {
                search.reset();
                stop();
                return false;
            }
            if (action == detail::LineSearch::Ahead) setSpeed(speed);
            lastSeen = now;
            return true;
        }
        if (!allDark() || fresh) {
            lastSeen = now;
        } else if ((uint16_t)(now - lastSeen) >= DarkMs) {
            stop();
            return false;
        }
        lastPosition = linePosition();
        search.found(lastPosition);
        // Only slow the inner wheel. The outer one then never needs more than the
        // requested speed, which it might not reach. The inner may not reverse.
        const int16_t inner =
            speed - (int32_t)speed * abs(lastPosition) / 500 * gainPercent / 100;
        lastInner = detail::toTicks(max(inner, 0));
        lastOuter = detail::toTicks(speed);
    }
    // Repeating the command also restarts the time of setDriveTimeout().
    motion_speed(lastPosition < 0 ? lastInner : lastOuter, lastPosition > 0 ? lastInner : lastOuter);
    return true;
}
