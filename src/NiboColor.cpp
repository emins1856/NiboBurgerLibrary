/* Colour recognition. BSD licence, see LICENSE. */
#include "NiboBurgerLib.h"
#include "niboburger/color.h"

NiboBurger::Color NiboBurger::detectColor()
{
    // Card colours measured by the original library, in the order of Color.
    static const uint32_t references[] PROGMEM = {
        COLOR_HSV_CAL_WHITE, COLOR_HSV_CAL_RED, COLOR_HSV_CAL_GREEN,
        COLOR_HSV_CAL_BLUE, COLOR_HSV_CAL_YELLOW
    };
    const uint32_t floor = surface_getColorHSV();
    if ((uint8_t)floor < 40) {
        return ColorBlack; // hue and saturation are noise when this dark
    }
    uint8_t best = ColorUnknown;
    uint16_t smallest = 600; // limit used by the original colour tutorial
    for (uint8_t i = 0; i < sizeof(references) / sizeof(references[0]); ++i) {
        const uint16_t difference =
            color_diff_hsv_bal(floor, pgm_read_dword(&references[i]), 20);
        if (difference < smallest) {
            smallest = difference;
            best = ColorWhite + i;
        }
    }
    return static_cast<Color>(best);
}

const __FlashStringHelper *NiboBurger::colorName(Color color)
{
    switch (color) {
    case ColorBlack: return F("black");
    case ColorWhite: return F("white");
    case ColorRed: return F("red");
    case ColorGreen: return F("green");
    case ColorBlue: return F("blue");
    case ColorYellow: return F("yellow");
    default: return F("unknown");
    }
}
