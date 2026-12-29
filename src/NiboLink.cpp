/*
 * Infrared messages. BSD licence, see LICENSE.
 *
 * Light on for 4 ms, off for 1 ms, then 16 bits of 2 ms: on-off is 1, off-on is 0
 * (Manchester code). The receiver compares both halves of a bit, so neither
 * daylight nor the distance needs a threshold. The second byte is a checksum.
 */
#include "NiboLink.h"
#include "niboburger/iodefs.h"
#include <util/crc16.h>

using namespace NiboBurger;

namespace {

constexpr uint16_t Half = 1000;  // microseconds
constexpr uint8_t Rise = 12;     // least change that counts as light

void light(bool on)
{
    if (on) {
        clear_output_bit(IO_EN_FL); // low active
        clear_output_bit(IO_EN_FR);
    } else {
        set_output_bit(IO_EN_FL);
        set_output_bit(IO_EN_FR);
    }
}

void waitUntil(unsigned long time)
{
    while ((long)(micros() - time) < 0) {
    }
}

uint8_t checksum(uint8_t number)
{
    return _crc_ibutton_update(0x4e, number);
}

// One conversion without the scanner, about 115 microseconds.
uint16_t sample(uint8_t pin)
{
    ADMUX = _BV(REFS1) | _BV(REFS0) | pin;
    ADCSRA |= _BV(ADSC);
    while (ADCSRA & _BV(ADSC)) {
    }
    return ADC;
}

// Take the converter from the scanner between two rounds, when no light is on.
void takeSensors()
{
    beginAnalog();
    analog_wait_update();
    ADCSRA &= ~_BV(ADIE);
    while (ADCSRA & _BV(ADSC)) {
    }
}

void returnSensors()
{
    analog_reenable();
}

bool readBits(uint8_t pin, unsigned long start, uint16_t &bits)
{
    for (uint8_t i = 0; i < 16; ++i) {
        uint16_t halves[2];
        for (uint8_t half = 0; half < 2; ++half) {
            waitUntil(start + Half / 3);
            halves[half] = sample(pin);
            halves[half] += sample(pin);
            start += Half;
        }
        const uint16_t change = halves[0] > halves[1] ? halves[0] - halves[1] : halves[1] - halves[0];
        if (change < Rise) return false; // no light in either half
        bits = bits << 1 | (halves[0] > halves[1]);
    }
    return true;
}

} // namespace

void NiboBurger::sendMessage(uint8_t number)
{
    const uint16_t bits = (uint16_t)number << 8 | checksum(number);
    takeSensors();
    unsigned long time = micros();
    light(true);
    waitUntil(time += 4 * Half);
    light(false);
    waitUntil(time += Half);
    for (uint16_t mask = 0x8000; mask; mask >>= 1) {
        light(bits & mask);
        waitUntil(time += Half);
        light(!(bits & mask));
        waitUntil(time += Half);
    }
    light(false);
    returnSensors();
}

bool NiboBurger::receiveMessage(uint8_t &number, uint16_t ms)
{
    takeSensors();
    const uint8_t pins[2] = {IO_ANALOG_BIT_SENS_FL, IO_ANALOG_BIT_SENS_FR};
    uint16_t dark[2];
    for (uint8_t i = 0; i < 2; ++i) dark[i] = sample(pins[i]);
    const unsigned long begun = millis();
    bool received = false;
    while (!received && millis() - begun < ms) {
        for (uint8_t i = 0; i < 2 && !received; ++i) {
            const uint16_t level = sample(pins[i]);
            if (level < dark[i] + Rise) {
                // Follow slow changes of the light from outside.
                dark[i] = level < dark[i] ? level : dark[i] + (level - dark[i] + 7) / 8;
                continue;
            }
            // The first light must last. Its end is the time base for the bits.
            const unsigned long rise = micros();
            delayMicroseconds(300);
            const uint16_t bright = sample(pins[i]);
            const uint16_t middle = (bright + dark[i]) / 2;
            while (sample(pins[i]) > middle && micros() - rise < 6 * Half) {
            }
            const unsigned long fall = micros();
            if (fall - rise < 5 * Half / 2 || fall - rise > 5 * Half) {
                dark[i] = sample(pins[i]);
                continue;
            }
            uint16_t bits = 0;
            if (readBits(pins[i], fall + Half - 115, bits) && checksum(bits >> 8) == (uint8_t)bits) {
                number = bits >> 8;
                received = true;
            }
        }
    }
    returnSensors();
    return received;
}
