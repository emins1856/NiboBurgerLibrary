/* Measuring the motors. BSD licence, see LICENSE. */
#include "NiboBurgerLib.h"
#include "NiboDetail.h"
#include "niboburger/storage.h"

using namespace NiboBurger;

namespace {

constexpr uint32_t Record = STORAGE_ENTRY(0x4e, 0x03, 1, 6);
constexpr uint8_t SlowTicks = 25, FastTicks = 55; // ticks/s, within reach of weak motors

struct Model {
    uint16_t friction[2];
    uint8_t feed[2];
};

void apply(const Model &model)
{
    motion_set_model(0, model.friction[0], model.feed[0]);
    motion_set_model(1, model.friction[1], model.feed[1]);
}

// Average power of both wheels while the controller holds a speed.
bool hold(int8_t ticks, uint16_t *power)
{
    uint32_t left = 0, right = 0;
    int16_t startLeft = 0, startRight = 0, endLeft, endRight;
    uint16_t begun = 0;
    for (uint16_t i = 0; i < 400; ++i) {
        motion_speed(ticks, ticks); // repeated because of setDriveTimeout()
        detail::pause(10);
        if (i < 300) continue; // weak motors need 3 s to settle
        if (i == 300) {
            readTicks(startLeft, startRight);
            begun = millis();
        }
        motion_status_t status;
        motion_get_status(&status);
        left += abs(status.pwm_left);
        right += abs(status.pwm_right);
        if (motion_state() != MOTION_SPEED) return false; // blocked
    }
    // If a wheel cannot reach the speed, its power says nothing about that speed.
    readTicks(endLeft, endRight);
    const uint16_t passed = (uint16_t)millis() - begun;
    const int16_t least = (uint32_t)abs(ticks) * passed / 1000 - 3;
    if (abs(endLeft - startLeft) < least || abs(endRight - startRight) < least) return false;
    // Forward and backward are added up, which gives twice the average.
    power[0] += left / 100;
    power[1] += right / 100;
    return true;
}

Model model = {{40, 40}, {64, 64}};

} // namespace

bool NiboBurger::calibrateMotors()
{
    beginDrive();
    stopMotors();
    uint16_t slow[2] = {0, 0}, fast[2] = {0, 0};
    for (int8_t way = 1; way >= -1; way -= 2) {
        const bool ok = hold(way * SlowTicks, slow) && hold(way * FastTicks, fast);
        detail::halt();
        if (!ok) return false;
        detail::pause(300);
    }
    Model measured;
    for (uint8_t i = 0; i < 2; ++i) {
        // power = friction + feed * speed, from two points
        const int16_t rise = fast[i] - slow[i];
        const int16_t feed = ((int32_t)rise * 4 + (FastTicks - SlowTicks) / 2) / (FastTicks - SlowTicks);
        const int16_t friction = slow[i] / 2 - (int16_t)((int32_t)feed * SlowTicks / 8);
        if (feed < 20 || feed > 160 || friction < -50 || friction > 400) return false;
        measured.feed[i] = feed;
        measured.friction[i] = max(friction, 0);
    }
    model = measured;
    apply(model);
    return true;
}

MotorReport NiboBurger::motorReport()
{
    MotorReport report;
    uint16_t top[2];
    for (uint8_t i = 0; i < 2; ++i) {
        const uint16_t ticks = (uint32_t)(MaxMotorPwm - model.friction[i]) * 8 / model.feed[i];
        top[i] = detail::scale(ticks, 1000, detail::ticksPerMeter);
    }
    report.frictionLeft = model.friction[0];
    report.frictionRight = model.friction[1];
    report.topSpeedLeft = top[0];
    report.topSpeedRight = top[1];
    report.imbalance = ((int32_t)top[0] - top[1]) * 200 / ((int32_t)top[0] + top[1]);
    return report;
}

bool NiboBurger::saveMotors()
{
    return storage_write(Record, &model);
}

bool NiboBurger::loadMotors()
{
    Model stored;
    if (!storage_read(Record, &stored)) return false;
    for (uint8_t i = 0; i < 2; ++i) {
        if (stored.feed[i] < 20 || stored.feed[i] > 160 || stored.friction[i] > 400) return false;
    }
    model = stored;
    apply(model);
    return true;
}
