/*
 * begin() has a file of its own, so that sketches which start single parts link
 * only those. BSD licence, see LICENSE.
 */
#include "NiboBurgerLib.h"

void NiboBurger::begin()
{
    beginLeds();
    beginDrive();
    beginSurface();
    loadDriveCalibration();
}
