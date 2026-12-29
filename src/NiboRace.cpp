/* Lap timer and line racing. BSD licence, see LICENSE. */
#include "NiboRace.h"
#include "NiboDetail.h"

using namespace NiboBurger;

namespace {

constexpr uint16_t SearchMs = 600;  // on a dark area, or lifted
constexpr uint16_t BlockedMs = 800; // without enough encoder ticks
constexpr uint8_t StepMs = 8;       // one round of the sensors
constexpr int16_t Friction = 100;   // least power that keeps a wheel turning

uint16_t travelled(int16_t left, int16_t right, int16_t fromLeft, int16_t fromRight)
{
    const int32_t both = (int32_t)(int16_t)((uint16_t)left - (uint16_t)fromLeft) +
                         (int16_t)((uint16_t)right - (uint16_t)fromRight);
    return both > 0 ? both * 500 / detail::ticksPerMeter : 0;
}

int16_t turned(int16_t left, int16_t right, int16_t fromLeft, int16_t fromRight)
{
    const int32_t change = (int32_t)(int16_t)((uint16_t)right - (uint16_t)fromRight) -
                           (int16_t)((uint16_t)left - (uint16_t)fromLeft);
    return detail::scale(change, 360, detail::ticksPerTurn);
}

} // namespace

void NiboBurger::startCountdown()
{
    for (uint8_t on = 4; on; --on) {
        setLeds(true, on > 1, on > 2, on > 3);
        detail::pause(1000);
    }
    setLeds(false, false, false, false);
}

void LapTimer::start()
{
    count = 0;
    started = false;
    onStrip = lineCrossing(); // standing on the strip does not count yet
    lastTime = bestTime = 0;
}

void LapTimer::begin(int16_t left, int16_t right)
{
    since = millis();
    startLeft = left;
    startRight = right;
    started = true;
}

uint16_t LapTimer::distance() const
{
    if (!started) return 0;
    int16_t left, right;
    readTicks(left, right);
    return travelled(left, right, startLeft, startRight);
}

bool LapTimer::update()
{
    const bool strip = lineCrossing();
    const bool arrived = strip && !onStrip;
    onStrip = strip;
    if (!arrived) return false;

    int16_t left, right;
    readTicks(left, right);
    if (!started) {
        begin(left, right);
        return false;
    }
    const uint16_t length = travelled(left, right, startLeft, startRight);
    if (length < shortest) return false;
    lastTime = millis() - since;
    lastDistance = length;
    lastTurn = turned(left, right, startLeft, startRight);
    if (!bestTime || lastTime < bestTime) bestTime = lastTime;
    if (count < 255) ++count;
    begin(left, right);
    return true;
}

void LineRacer::start()
{
    timer.start();
    stopMotors(); // clears the result of an earlier movement
    lastSeen = lastStep = lastTurning = millis();
    int16_t left, right;
    readTicks(left, right);
    ticksLeft = left;
    ticksRight = right;
    positions[0] = positions[1] = positions[2] = linePosition();
    lap = false;
    search.reset();
    active = true;
}

bool LineRacer::lapCompleted()
{
    const bool result = lap;
    lap = false;
    return result;
}

bool LineRacer::fail()
{
    stopMotors();
    active = false;
    return false;
}

// Steer from -1000 (left) to 1000 (right).
bool LineRacer::give(int16_t steer)
{
    const int16_t outer = (int32_t)MaxMotorPwm * constrain(profile.power, 30, 100) / 100;
    const int16_t share = 1000 - min(abs(steer), 1000);
    const int16_t inner = share ? Friction + (int32_t)(outer - Friction) * share / 1000 : 0;
    setMotorPwm(steer < 0 ? inner : outer, steer > 0 ? inner : outer);
    return true;
}

bool LineRacer::run()
{
    if (!active) return false;
    if (timer.update()) lap = true;
    const uint16_t now = millis();
    if ((uint16_t)(now - lastStep) < StepMs) return true;
    lastStep = now;

    // The wheels must turn. A slow robot makes more than 20 ticks per second.
    int16_t left, right;
    readTicks(left, right);
    // Both directions count, because it may turn on the spot at a corner.
    if ((uint16_t)abs((int16_t)((uint16_t)left - (uint16_t)ticksLeft)) +
            (uint16_t)abs((int16_t)((uint16_t)right - (uint16_t)ticksRight)) >= 16) {
        ticksLeft = left;
        ticksRight = right;
        lastTurning = now;
    } else if ((uint16_t)(now - lastTurning) > BlockedMs) {
        return fail();
    }

    const bool visible = detail::lineBelow();
    if (!visible) {
        const auto action = search.next(70);
        if (action == detail::LineSearch::Lost) return fail();
        lastSeen = now;
        return action == detail::LineSearch::Ahead ? give(0) : true;
    }
    if (!lineCrossing()) {
        lastSeen = now;
    } else if ((uint16_t)(now - lastSeen) > SearchMs) {
        return fail();
    }

    const int16_t position = linePosition();
    search.found(position);
    // Change over the last three steps, about 24 ms.
    const int16_t change = position - positions[2];
    positions[2] = positions[1];
    positions[1] = positions[0];
    positions[0] = position;
    const int32_t steer = ((int32_t)position * profile.gain + (int32_t)change * profile.damping * 4) / 50;
    return give(constrain(steer, -1000L, 1000L));
}
