/* Statistics and loop time. BSD licence, see LICENSE. */
#include "NiboDiagnostics.h"
#include "NiboDetail.h"
#include <math.h>

using namespace NiboBurger;

// Welford's method: accurate without storing the values.
void Statistics::add(int16_t value)
{
    if (!n || value < low) low = value;
    if (!n || value > high) high = value;
    ++n;
    const float before = value - average;
    average += before / n;
    squares += before * (value - average);
}

float Statistics::deviation() const
{
    return n > 1 ? sqrt(squares / (n - 1)) : 0;
}

void LoopMonitor::reset()
{
    *this = LoopMonitor();
}

void LoopMonitor::mark()
{
    const unsigned long now = micros();
    if (started) {
        const unsigned long passed = now - last;
        if (passed > worst) worst = passed;
        if (passes == 65535 || total > 0x7fffffff) { // keep the average, forget the rest
            total /= 2;
            passes /= 2;
        }
        total += passed;
        ++passes;
    }
    started = true;
    last = now;
}

void NiboBurger::showDigits(uint16_t value)
{
    uint16_t place = 10000;
    while (place > 1 && place > value) place /= 10;
    for (; place; place /= 10) {
        showNumber(value / place % 10);
        detail::pause(1200);
        setLeds(false, false, false, false);
        detail::pause(400);
    }
}
