/* Infrared obstacle detection. BSD licence, see LICENSE. */
#include "NiboBurgerLib.h"
#include "NiboDetail.h"

namespace {

uint8_t clearLevel[4]; // readings without an obstacle, FL FR FLL FRR

uint16_t brickPair(uint8_t outer, uint8_t inner)
{
    const uint16_t a = NiboBurger::irLevel(outer);
    const uint16_t b = NiboBurger::irLevel(inner);
    return a > b ? a : b;
}

} // namespace

uint16_t NiboBurger::irLevel(uint8_t slot)
{
    const uint16_t reading = analog_getValueExt(slot, ANALOG_DIFFERENTIAL);
    const uint8_t index = slot - ANALOG_FL;
    const uint8_t base = index < 4 ? clearLevel[index] : 0;
    return reading > base ? reading - base : 0;
}

void NiboBurger::detail::nextReadings()
{
    beginAnalog();
    analogUpdated(); // forget the round in progress
    for (uint8_t rounds = 0; rounds < 2;) {
        if (analogUpdated()) ++rounds;
        yield();
    }
}

bool NiboBurger::calibrateObstacles()
{
    bool usable = true;
    for (uint8_t i = 0; i < 4; ++i) {
        clearLevel[i] = 0;
    }
    uint8_t highest[4] = {0, 0, 0, 0};
    for (uint8_t n = 0; n < 16; ++n) {
        detail::nextReadings();
        for (uint8_t i = 0; i < 4; ++i) {
            const uint16_t level = irLevel(ANALOG_FL + i);
            if (level > 100) {
                usable = false; // something is close, or a brick is not shielded
            } else if (level > highest[i]) {
                highest[i] = level;
            }
        }
    }
    if (usable) {
        for (uint8_t i = 0; i < 4; ++i) {
            clearLevel[i] = highest[i];
        }
    }
    return usable;
}

bool NiboBurger::obstacleAhead()
{
    return irLevel(ANALOG_FL) > ObstacleLevel || irLevel(ANALOG_FR) > ObstacleLevel;
}

uint16_t NiboBurger::irLeft()
{
    return brickPair(ANALOG_FLL, ANALOG_FL);
}

uint16_t NiboBurger::irRight()
{
    return brickPair(ANALOG_FRR, ANALOG_FR);
}

uint8_t NiboBurger::obstacles(uint16_t threshold)
{
    uint8_t found = 0;
    if (irLeft() > threshold) {
        found |= ObstacleLeft;
    }
    if (irRight() > threshold) {
        found |= ObstacleRight;
    }
    return found;
}
