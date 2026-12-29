/* Faster sensor rounds for a part of the sensors. BSD licence, see LICENSE. */
#include "NiboBurgerLib.h"
#include "NiboDetail.h"
#include "niboburger/iodefs.h"
#include <util/atomic.h>

extern "C" {
extern uint8_t analog_pos;
uint8_t analog_next_position(uint8_t position);
}

namespace {

// The scanner in analog.c takes six conversions per sensor, in this order:
// BL FLL FL BC FR FRR BR, two special ones, then buttons and battery.
constexpr uint8_t Steps = 6, Blocks = 9, KeyBlock = Blocks * Steps, LastStep = KeyBlock + 12;
constexpr uint16_t Floor = 0b001001001, Front = 0b000110110;

uint16_t selected; // one bit per sensor, 0 for all

} // namespace

// Runs in the interrupt of the analog converter.
uint8_t analog_next_position(uint8_t position)
{
    static uint8_t rounds;
    if (!selected || position > KeyBlock) return position;
    uint8_t block = 0;
    for (uint8_t rest = position; rest >= Steps; rest -= Steps) ++block;
    if (block * Steps != position) return position;
    while (block < Blocks && !(selected & (1U << block))) ++block;
    // Buttons and battery only need every fourth round.
    if (block == Blocks && (++rounds & 3)) return LastStep;
    return block * Steps;
}

void NiboBurger::focusSensors(SensorFocus focus)
{
    beginAnalog();
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        selected = focus == FloorSensors ? Floor : focus == FrontSensors ? Front : 0;
        // Sensors that are not read any more must not keep an old value or their light.
        for (uint8_t slot = ANALOG_BL; slot <= ANALOG_BCR; ++slot) {
            const bool floor = slot <= ANALOG_BR;
            if (focus == AllSensors || (focus == FloorSensors ? floor : slot >= ANALOG_FL && slot <= ANALOG_FRR)) continue;
            analog_samples[slot] = analog_samples[slot + ANALOG_CNT] = 0;
        }
        set_output_bit(IO_EN_BL);
        set_output_bit(IO_EN_BC);
        set_output_bit(IO_EN_BR);
        set_output_bit(IO_EN_FL);
        set_output_bit(IO_EN_FR);
        set_output_bit(IO_EN_FLL);
        set_output_bit(IO_EN_FRR);
        analog_pos = LastStep; // begin a new round
    }
    detail::nextReadings();
}
