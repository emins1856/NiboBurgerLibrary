/* Floor sensors: brightness and colour. BSD licence, see LICENSE. */
#include "NiboBurgerLib.h"

void NiboBurger::beginSurface()
{
    surface_init();
}

uint16_t NiboBurger::readSurface(uint8_t sensor)
{
    return surface_get(sensor);
}

uint32_t NiboBurger::surfaceRgb()
{
    return surface_getColorRGB();
}

uint32_t NiboBurger::surfaceHsv()
{
    return surface_getColorHSV();
}

void NiboBurger::calibrateBlack()
{
    surface_calibrateBlack();
}

bool NiboBurger::calibrateWhite()
{
    surface_calibrateWhite();
    return surface_isCalibrated();
}

bool NiboBurger::saveCalibration()
{
    if (!surface_isCalibrated()) {
        return false;
    }
    surface_writePersistent();
    return true;
}
