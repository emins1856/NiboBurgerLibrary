/* Aligning the robot with a line on the floor. BSD licence, see LICENSE. */
#include "NiboBurgerLib.h"
#include "NiboDetail.h"

namespace {

constexpr int16_t Edge = 512;      // brightness in the middle of the edge
constexpr int16_t Near = 350;      // both sensors are on the edge
constexpr int16_t Alike = 150;     // and see almost the same
constexpr uint16_t LongestMs = 6000;

} // namespace

/*
 * The brightness changes gradually at the edge of the line. Each sensor
 * therefore tells how far it is from the edge. The robot moves until both see the
 * same: the sum of the errors drives it forward or back, the difference turns it.
 */
bool NiboBurger::alignToLine(uint16_t maximum)
{
    if (!driveUntil(lineVisible, maximum, 50)) return false;
    const uint16_t start = millis();
    uint16_t steady = start;
    while ((uint16_t)((uint16_t)millis() - start) < LongestMs) {
        yield();
        if (driveState() == DriveStalled) return false;
        // Positive while the sensor is still in front of the line.
        const int16_t left = constrain((int16_t)readSurface(SURFACE_L) - Edge, -Edge, Edge);
        const int16_t right = constrain((int16_t)readSurface(SURFACE_R) - Edge, -Edge, Edge);
        if (abs(left) > Near || abs(right) > Near || abs(left - right) > Alike) {
            steady = millis();
        } else {
            stop(); // small corrections would only make it swing
            if ((uint16_t)((uint16_t)millis() - steady) < 400) continue;
            detail::halt();
            return true;
        }
        const int16_t ahead = (left + right) / 32, around = (right - left) / 20;
        setSpeed(ahead - around, ahead + around);
    }
    detail::halt();
    return false;
}
