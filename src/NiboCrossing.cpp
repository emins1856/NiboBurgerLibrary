/* Crossings of dark lines. BSD licence, see LICENSE. */
#include "NiboBurgerLib.h"
#include "NiboDetail.h"
#include "niboburger/storage.h"

using namespace NiboBurger::detail;

namespace {

constexpr uint32_t Record = STORAGE_ENTRY(0x4e, 0x02, 1, 2);
constexpr uint16_t Dark = 500;
uint16_t offset; // mm from the detection of a crossing to its centre

bool centreDark()
{
    return NiboBurger::readSurface(SURFACE_C) < Dark;
}

// Ticks of both wheels until the centre sensor changes to dark or bright.
bool reach(bool dark, uint16_t &ticks)
{
    while (centreDark() != dark) {
        yield();
        if (!NiboBurger::isMoving()) return false;
    }
    int16_t left, right;
    NiboBurger::readTicks(left, right);
    ticks = (uint16_t)abs(left) + (uint16_t)abs(right);
    return true;
}

} // namespace

bool NiboBurger::lineCrossing()
{
    return readSurface(SURFACE_L) < Dark && centreDark() && readSurface(SURFACE_R) < Dark;
}

uint16_t NiboBurger::crossingOffset()
{
    return offset;
}

bool NiboBurger::setCrossingOffset(uint16_t mm)
{
    if (mm < 10 || mm > 150) return false; // the robot is 108 mm long
    offset = mm;
    return true;
}

/*
 * Drive across the line, turn round and reverse until the sensor is back at
 * the same edge. The robot then has moved twice the distance between sensor and
 * axle, less the distance it had already passed the edge.
 */
bool NiboBurger::calibrateCrossing()
{
    if (centreDark()) return false;
    uint16_t first, second, end, back;
    int16_t left, right;
    readTicks(left, right, true);
    startDistance(250, 50);
    const bool found = reach(true, first) && reach(false, second);
    halt();
    pause(200);
    readTicks(left, right, true);
    if (!found || centreDark() || !turn(180)) return false;
    end = left + right;
    pause(200);
    readTicks(left, right, true);
    startDistance(-250, 50);
    const bool again = reach(true, back);
    halt();
    if (!again) return false;
    // Sums of both wheels. Half the line width leads to the centre.
    const uint16_t ticks = (back + (end - first)) / 2 + (second - first) / 2;
    return setCrossingOffset(scale(ticks, 500, ticksPerMeter));
}

bool NiboBurger::saveCrossingOffset()
{
    return offset && storage_write(Record, &offset);
}

bool NiboBurger::loadCrossingOffset()
{
    uint16_t value;
    return storage_read(Record, &value) && setCrossingOffset(value);
}

bool NiboBurger::followToCrossing(int16_t speed, bool (*condition)())
{
    if (!offset && !loadCrossingOffset()) return false;
    if (driveState() != DriveSpeed) stopMotors();
    bool clear = false; // ignore a crossing below the sensors at the start
    for (;;) {
        yield();
        if (condition && condition()) {
            halt();
            return false;
        }
        if (!lineCrossing()) {
            clear = true;
        } else if (clear) {
            return driveDistance(offset, speed);
        }
        if (!followLine(speed)) return false;
    }
}

bool NiboBurger::turnToLine(int16_t degrees)
{
    const uint16_t wanted = abs(degrees);
    // Look for the line from 45 degrees before to 45 degrees after the angle.
    const uint16_t first = scale(wanted > 45 ? wanted - 45 : 0, ticksPerTurn, 360);
    int16_t left, right;
    readTicks(left, right, true);
    startTurn(degrees < 0 ? degrees - 45 : degrees + 45);
    while (isMoving()) {
        yield();
        readTicks(left, right);
        if ((uint16_t)abs(right - left) < first || !centreDark()) continue;
        const int16_t position = linePosition();
        // Stop when the line has reached the middle, coming from that side.
        if (degrees < 0 ? position < 150 : position > -150) {
            halt();
            return true;
        }
    }
    return false;
}
