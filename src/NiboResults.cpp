/* Results in EEPROM. The PC tool nibo_results.py reads this format.
 * BSD licence, see LICENSE. */
#include "NiboRace.h"
#include "niboburger/storage.h"
#include <avr/eeprom.h>

using namespace NiboBurger;

namespace {

static_assert(sizeof(Result) == 8, "The PC tool expects 8 bytes");

struct Header {
    uint16_t runs;  // number of the newest run
    uint8_t robot;
    uint8_t count;  // stored results
};

constexpr uint32_t Record = STORAGE_ENTRY(0x4e, 0x04, 1, sizeof(Header) + MaxResults * sizeof(Result));

uint8_t *address(uint8_t slot)
{
    const uint16_t base = storage_locate(Record, 0);
    return base ? (uint8_t *)(base + sizeof(Header) + slot * sizeof(Result)) : nullptr;
}

bool load(Header &header)
{
    const uint16_t base = storage_locate(Record, 0);
    if (!base) return false;
    eeprom_read_block(&header, (const void *)base, sizeof header);
    return header.count <= MaxResults;
}

bool store(const Header &header)
{
    const uint16_t base = storage_locate(Record, 1);
    if (!base) return false; // EEPROM full
    eeprom_update_block(&header, (void *)base, sizeof header);
    return true;
}

} // namespace

bool NiboBurger::setRobotNumber(uint8_t number)
{
    Header header;
    if (!load(header)) header = {0, 0, 0};
    header.robot = number;
    return number < 255 && store(header);
}

bool NiboBurger::saveResult(uint8_t course, unsigned long ms, int16_t detail)
{
    Header header;
    if (course == 0 || course == 255 || !ms || ms > 655000UL) return false;
    if (!load(header)) {
        header = {0, 0, 0};
        if (!store(header)) return false;
    }
    ++header.runs;
    if (header.count < MaxResults) ++header.count;
    const Result result = {header.runs, (uint16_t)((ms + 5) / 10), detail, course, header.robot};
    // The header comes last, so an interrupted write is not counted.
    eeprom_update_block(&result, address(header.runs % MaxResults), sizeof result);
    return store(header);
}

uint8_t NiboBurger::resultCount()
{
    Header header;
    return load(header) ? header.count : 0;
}

bool NiboBurger::readResult(uint8_t index, Result &result)
{
    Header header;
    if (!load(header) || index >= header.count) return false;
    const uint16_t run = header.runs - index;
    eeprom_read_block(&result, address(run % MaxResults), sizeof result);
    return result.run == run;
}

unsigned long NiboBurger::bestResult(uint8_t course)
{
    uint16_t best = 0;
    Result result;
    for (uint8_t i = 0; i < MaxResults; ++i) {
        if (readResult(i, result) && result.course == course && (!best || result.time < best)) {
            best = result.time;
        }
    }
    return best * 10UL;
}

void NiboBurger::clearResults()
{
    Header header;
    if (load(header)) {
        header.count = 0;
        store(header);
    }
}
