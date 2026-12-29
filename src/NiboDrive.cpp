/* Start of the drive, motor power and encoder ticks. BSD licence, see LICENSE. */
#include "NiboRoboLibBurger.h"
#include "niboburger/motion.h"
#include "niboburger/odometry.h"
#include <util/atomic.h>

void NiboBurger::beginDrive()
{
    static bool initialized;
    if (!initialized) {
        initialized = true;
        motion_init();
    }
}

void NiboBurger::setMotorPwm(int16_t left, int16_t right)
{
    motion_pwm(left, right);
}

void NiboBurger::stopMotors()
{
    motion_off();
}

void NiboBurger::readTicks(int16_t &left, int16_t &right, bool reset)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        left = odometry_getLeft(reset);
        right = odometry_getRight(reset);
    }
}
