/*
 * Shared by the movement sources, not part of the public interface.
 * BSD licence, see LICENSE.
 */
#ifndef NIBO_DETAIL_H
#define NIBO_DETAIL_H

#include <stdint.h>

namespace NiboBurger {
namespace detail {

extern uint16_t ticksPerMeter;
extern uint16_t ticksPerTurn;

// value * multiplier / divisor, rounded to nearest and limited to 16 bits.
int16_t scale(int32_t value, uint16_t multiplier, uint16_t divisor);

// Millimetres to encoder ticks.
int16_t toTicks(int16_t mm);

// True if a line is below the sensors, also between two of them.
bool lineBelow();

// Looks for a line that disappeared. See NiboLine.cpp.
class LineSearch {
public:
    enum Action : uint8_t { Found, First, Second, Back, Ahead, Lost };
    void found(int16_t position); // call it with every reading of the line
    Action next(int16_t speed);   // one step without a line
    bool active() const { return action != Found; }
    void reset() { *this = LineSearch(); }

private:
    int16_t start = 0;
    int16_t average = 0; // line position over the last centimetres
    uint8_t last = 0, remember = 0;
    int8_t side = 0;     // of the last corner: 1 is right
    Action action = Found;
};

// True after a pause of more than about a second between two calls with the same
// variable. Functions that are called continuously take this for a new start, even
// if the robot is already driving. Old times then do not count.
bool paused(uint16_t &last);

// Wait while yield() keeps running.
void pause(uint16_t ms);

// Wait for a complete round of new sensor readings.
void nextReadings();

// Stop smoothly and wait until the motors are off.
void halt();

} // namespace detail
} // namespace NiboBurger

#endif
