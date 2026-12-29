/* Automatic drive calibration with lines on the floor. BSD licence, see LICENSE. */
#include "NiboBurgerLib.h"
#include "NiboDetail.h"
#include "niboburger/storage.h"

using namespace NiboBurger::detail;

namespace {

// Record in the EEPROM directory of the original library. Its own entries use
// the owners 0x01 and 0x02, and readers skip records they do not know.
constexpr uint32_t Record = STORAGE_ENTRY(0x4e, 0x01, 1, 4);

bool onLine = false;

// True when the centre sensor arrives on a dark line.
bool lineStarts()
{
    const uint16_t level = NiboBurger::readSurface(SURFACE_C);
    if (onLine) {
        if (level > 600) onLine = false;
        return false;
    }
    if (level < 300) onLine = true;
    return onLine;
}

// Keep driving until "lines" more lines have started.
bool cross(uint8_t lines)
{
    while (lines) {
        yield();
        if (!NiboBurger::isMoving()) return false; // blocked, or line not found
        if (lineStarts()) --lines;
    }
    return true;
}

// Ticks of both wheels between two lines. Zero if that fails.
uint16_t measure(uint8_t lines)
{
    onLine = NiboBurger::readSurface(SURFACE_C) < 600;
    int16_t left, right;
    if (!cross(1)) return 0;
    NiboBurger::readTicks(left, right, true);
    if (!cross(lines)) return 0;
    NiboBurger::readTicks(left, right);
    return (uint16_t)abs(left) + (uint16_t)abs(right);
}

} // namespace

bool NiboBurger::calibrateDistance(uint16_t mm)
{
    if (mm < 100 || mm > 2000) return false;
    // Search at most 200 mm for the first line and allow 30 % for the rest.
    startDistance(200 + mm + mm / 10 * 3, 50);
    const uint16_t ticks = measure(1);
    stop();
    return ticks && setDriveCalibration((ticks * 500UL + mm / 2) / mm, ticksPerTurn);
}

bool NiboBurger::calibrateTurn()
{
    // The sensor crosses a straight line twice per turn. The start needs up to
    // one turn, the measurement three, and one is spare.
    startTurn(5 * 360 + 180, 50);
    const uint16_t ticks = measure(6);
    stop();
    return ticks && setDriveCalibration(ticksPerMeter, (ticks + 1) / 3);
}

void NiboBurger::driveCalibration(uint16_t &metre, uint16_t &fullTurn)
{
    metre = ticksPerMeter;
    fullTurn = ticksPerTurn;
}

bool NiboBurger::saveDriveCalibration()
{
    const uint16_t values[2] = {ticksPerMeter, ticksPerTurn};
    return storage_write(Record, values);
}

bool NiboBurger::loadDriveCalibration()
{
    uint16_t values[2];
    return storage_read(Record, values) && setDriveCalibration(values[0], values[1]);
}
