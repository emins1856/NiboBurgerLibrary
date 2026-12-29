/* Wall following with the angled front sensors. BSD licence, see LICENSE. */
#include "NiboBurgerLib.h"
#include "NiboDetail.h"

namespace {

constexpr uint16_t CornerMs = 6000; // longest search around an outer corner
constexpr uint8_t PassBy = 80;      // mm straight on before curving round it

uint8_t slotOf(uint8_t side)
{
    return side == NiboBurger::ObstacleLeft ? ANALOG_FLL : ANALOG_FRR;
}

// Logarithm to base 2 with 5 fractional bits. Reflected light falls steeply
// with distance. The logarithm makes equal steps in distance more alike.
int16_t logarithm(uint16_t value)
{
    int16_t result = 0;
    while (value >= 64) {
        value >>= 1;
        result += 32;
    }
    while (value && value < 32) {
        value <<= 1;
        result -= 32;
    }
    return result + value;
}

int16_t learnedLeft, learnedRight; // logarithms, 0 if unknown

// Logarithms of both forward sensors, averaged to reduce the noise.
bool readAhead(uint8_t rounds, int16_t &left, int16_t &right)
{
    uint16_t sumLeft = 0, sumRight = 0;
    for (uint8_t i = 0; i < rounds; ++i) {
        NiboBurger::detail::nextReadings();
        sumLeft += NiboBurger::irLevel(ANALOG_FL);
        sumRight += NiboBurger::irLevel(ANALOG_FR);
    }
    // Sums instead of averages keep the fractions.
    left = logarithm(sumLeft);
    right = logarithm(sumRight);
    return sumLeft >= 5 * rounds && sumRight >= 5 * rounds;
}

} // namespace

uint16_t NiboBurger::wallLevel(uint8_t side)
{
    uint16_t sum = 0;
    for (uint8_t i = 0; i < 16; ++i) {
        detail::nextReadings();
        sum += irLevel(slotOf(side));
    }
    return sum / 16;
}

bool NiboBurger::followWall(uint8_t side, uint16_t target, int16_t speed)
{
    static unsigned long lastSeen;
    static uint16_t lastCall;

    const DriveState state = driveState();
    if (state == DriveStalled || state == DriveTimeout || target < 8) {
        stop();
        return false;
    }
    const uint16_t level = irLevel(slotOf(side));
    const unsigned long now = millis();
    const bool fresh = detail::paused(lastCall) || state != DriveSpeed;
    int16_t near, far; // speed of the wheel next to the wall and of the other
    if (obstacleAhead()) {
        // Inner corner: turn away on the spot.
        lastSeen = now;
        near = min(speed, DefaultTurnSpeed);
        far = -near;
    } else if (level < 3 || level < target / 8) {
        // Outer corner, or no wall at all: curve towards the wall.
        if (fresh) {
            lastSeen = now;
        } else if (now - lastSeen > CornerMs) {
            stop();
            return false;
        }
        // The sensor looks ahead, so the robot itself is not past the corner yet.
        const bool passing = (now - lastSeen) * speed < PassBy * 1000UL;
        near = passing ? speed : speed / 3;
        far = speed;
    } else {
        lastSeen = now;
        // One doubling of the reading is an error of 32.
        const int16_t error = constrain(logarithm(level) - logarithm(target), -48, 48);
        const int16_t less = (int32_t)speed * abs(error) / 60;
        near = error < 0 ? speed - less : speed;
        far = error > 0 ? speed - less : speed;
    }
    if (side == ObstacleLeft) {
        setSpeed(near, far);
    } else {
        setSpeed(far, near);
    }
    return true;
}

bool NiboBurger::learnWallAhead()
{
    detail::halt();
    int16_t left, right;
    learnedLeft = learnedRight = 0;
    if (!readAhead(16, left, right)) return false;
    // The logarithm of four times the value is larger by 2 * 32.
    learnedLeft = left - 64;
    learnedRight = right - 64;
    return true;
}

bool NiboBurger::alignToWall()
{
    if (!learnedLeft) return false;
    if (driveState() != DriveSpeed) stopMotors(); // clears an earlier result
    const uint16_t start = millis();
    uint8_t steady = 0;
    while ((uint16_t)((uint16_t)millis() - start) < 6000) {
        int16_t left, right;
        const bool seen = readAhead(4, left, right);
        if (driveState() == DriveStalled) return false; // stays visible for the caller
        if (!seen) break;
        // Positive if the sensor is too close. 32 is twice the light.
        left -= learnedLeft;
        right -= learnedRight;
        if (abs(left + right) <= 8 && abs(left - right) <= 3) {
            stop();
            if (++steady < 4) continue;
            detail::halt();
            return true;
        }
        steady = 0;
        const int16_t back = constrain((left + right) / 4, -40, 40);
        int16_t around = constrain((left - right) / 2, -25, 25);
        // Slower than this a wheel hardly turns.
        if (abs(left - right) > 3 && abs(around) < 6) around = left > right ? 6 : -6;
        setSpeed(-back - around, -back + around);
    }
    detail::halt();
    return false;
}
