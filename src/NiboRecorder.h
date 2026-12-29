/*
 * NiboBurgerLib recorder: keeps measurements while the robot drives. Save them
 * and copy them to a PC with tools/nibo_results.py. BSD licence, see LICENSE.
 */
#ifndef NIBO_RECORDER_H
#define NIBO_RECORDER_H

#include "NiboBurgerLib.h"

namespace NiboBurger {

/*
 *   Recorder recorder;           // 246 bytes of SRAM
 *   recorder.start(2, 100);      // two values every 100 ms, 6 s in total
 *   if (recorder.due()) {        // in loop()
 *       recorder.add(irLeft());
 *       recorder.add(irRight());
 *   }
 *   recorder.save();             // robot at rest, takes about 2 s
 */
class Recorder {
public:
    static const uint8_t Capacity = 120; // values

    /* label: 100 to 255 for your own recordings, stored with the data. */
    void start(uint8_t channels, uint16_t interval, uint8_t label = 100);

    /* True when it is time for the next row. False if the memory is full. */
    bool due();
    bool add(int16_t value);

    bool full() const { return data.count + data.channels > Capacity; }
    uint8_t count() const { return data.count; }
    uint8_t label() const { return data.label; }
    uint8_t late() const { return data.late; } // rows more than half an interval late

    int16_t value(uint8_t index) const { return index < data.count ? data.values[index] : 0; }
    void set(uint8_t index, int16_t value);

    /* EEPROM. A new recording replaces the previous one. */
    bool save() const;
    bool load();

private:
    struct {
        uint16_t interval;
        uint8_t label, channels, count, late;
        int16_t values[Capacity];
    } data = {};
    unsigned long next = 0;
};

} // namespace NiboBurger

#endif
