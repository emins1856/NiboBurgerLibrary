/* Diagnostics. BSD licence, see LICENSE. */
#include "NiboDiagnostics.h"
#include "NiboDetail.h"

using namespace NiboBurger;

DriveStatus NiboBurger::driveStatus()
{
    motion_status_t raw;
    motion_get_status(&raw);
    DriveStatus status;
    status.lagLeft = detail::scale(raw.lag_left, 1000, detail::ticksPerMeter);
    status.lagRight = detail::scale(raw.lag_right, 1000, detail::ticksPerMeter);
    status.powerLeft = (int32_t)raw.pwm_left * 100 / MaxMotorPwm;
    status.powerRight = (int32_t)raw.pwm_right * 100 / MaxMotorPwm;
    return status;
}
