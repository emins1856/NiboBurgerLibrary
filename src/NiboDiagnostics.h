/* NiboBurgerLib diagnostics: find out what the robot is doing.
 * BSD licence, see LICENSE. */
#ifndef NIBO_DIAGNOSTICS_H
#define NIBO_DIAGNOSTICS_H

#include "NiboBurgerLib.h"

namespace NiboBurger {

/*
 * SRAM in bytes that was never used since the reset. Keep at least 100 bytes
 * free. malloc() and String are not included.
 */
uint16_t unusedMemory();

/* Show a decimal number digit by digit, each as a binary number. */
void showDigits(uint16_t value);

/* The drive controller at this moment. */
struct DriveStatus {
    int16_t lagLeft, lagRight;    // mm behind the commanded position
    int8_t powerLeft, powerRight; // percent of the full motor power
};
DriveStatus driveStatus();

/* Duration of loop(): call mark() once per pass. */
class LoopMonitor {
public:
    void mark();
    void reset();
    unsigned long longest() const { return worst; }  // microseconds
    unsigned long average() const { return passes ? total / passes : 0; }

private:
    unsigned long last = 0, worst = 0, total = 0;
    uint16_t passes = 0;
    bool started = false;
};

/* Mean and spread of repeated measurements, up to 65535 values. */
class Statistics {
public:
    void add(int16_t value);
    void clear() { *this = Statistics(); }
    uint16_t count() const { return n; }
    int16_t smallest() const { return low; }
    int16_t largest() const { return high; }
    float mean() const { return average; }
    float deviation() const; // standard deviation of the sample

private:
    float average = 0, squares = 0;
    uint16_t n = 0;
    int16_t low = 0, high = 0;
};

} // namespace NiboBurger

#endif
