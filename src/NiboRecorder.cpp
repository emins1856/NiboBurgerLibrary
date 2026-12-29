/* Recorder. The PC tool nibo_results.py reads this format.
 * BSD licence, see LICENSE. */
#include "NiboRecorder.h"
#include "niboburger/storage.h"

using namespace NiboBurger;

namespace {
constexpr uint32_t Record = STORAGE_ENTRY(0x4e, 0x05, 1, 6 + Recorder::Capacity * 2);
}

void Recorder::start(uint8_t channels, uint16_t interval, uint8_t label)
{
    data.interval = max(interval, 1);
    data.channels = constrain(channels, 1, Capacity);
    data.label = label;
    data.count = data.late = 0;
    next = millis();
}

bool Recorder::due()
{
    const long waited = millis() - next;
    if (waited < 0 || !data.channels || full()) return false;
    if (waited > data.interval / 2 && data.late < 255) ++data.late;
    next += data.interval; // fixed times, so that delays do not add up
    return true;
}

bool Recorder::add(int16_t value)
{
    if (data.count >= Capacity) return false;
    data.values[data.count++] = value;
    return true;
}

void Recorder::set(uint8_t index, int16_t value)
{
    if (index < data.count) data.values[index] = value;
}

bool Recorder::save() const
{
    static_assert(sizeof data == 6 + Capacity * 2, "The PC tool expects this size");
    return storage_write(Record, &data);
}

bool Recorder::load()
{
    if (!storage_read(Record, &data) || data.count > Capacity) {
        data.count = 0;
        return false;
    }
    return true;
}
