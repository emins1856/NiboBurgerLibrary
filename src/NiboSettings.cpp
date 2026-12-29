/* Settings with buttons and LEDs. BSD licence, see LICENSE. */
#include "NiboSettings.h"
#include "NiboDetail.h"
#include "niboburger/storage.h"

using namespace NiboBurger;

namespace {
constexpr uint32_t Record = STORAGE_ENTRY(0x4e, 0x07, 1, 8);
}

void Settings::edit()
{
    stopMotors();
    for (uint8_t i = 0; i < count; ++i) {
        const uint8_t sign = i < 4 ? 1 << i : 1 | 2 << (i - 4); // LED 1, 2, 3, 4, then pairs
        for (uint8_t blink = 0; blink < 4; ++blink) {
            showNumber(blink & 1 ? 0 : sign);
            detail::pause(200);
        }
        for (;;) {
            showNumber(list[i].step);
            const uint8_t button = waitForButton();
            if (button == ButtonA) break;
            if (button == ButtonB && list[i].step) --list[i].step;
            if (button == ButtonC && list[i].step < 15) ++list[i].step;
        }
    }
    showNumber(0);
    save();
}

bool Settings::save() const
{
    uint8_t data[8] = {number, 0, 0, 0, 0, 0, 0, 0};
    for (uint8_t i = 0; i < count; ++i) data[i + 1] = list[i].step;
    return storage_write(Record, data);
}

bool Settings::load()
{
    uint8_t data[8];
    if (!storage_read(Record, data) || data[0] != number) return false;
    for (uint8_t i = 0; i < count; ++i) {
        if (data[i + 1] > 15) return false;
    }
    for (uint8_t i = 0; i < count; ++i) list[i].step = data[i + 1];
    return true;
}
