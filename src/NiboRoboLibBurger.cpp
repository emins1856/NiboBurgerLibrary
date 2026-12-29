/* LEDs. BSD licence, see LICENSE. */
#include "NiboBurgerLib.h"

void NiboBurger::beginLeds()
{
    led_init();
}

void NiboBurger::showNumber(uint8_t number)
{
    setLeds(number & 1, number & 2, number & 4, number & 8);
}

void NiboBurger::showLevel(uint16_t value, uint16_t full)
{
    // Five equal bands: 0, 1, 2, 3 or 4 LEDs.
    const uint32_t scaled = (uint32_t)value * 5;
    setLeds(full && scaled >= full, full && scaled >= 2UL * full,
            full && scaled >= 3UL * full, full && scaled >= 4UL * full);
}
