/* Unused SRAM. BSD licence, see LICENSE. */
#include "NiboDiagnostics.h"

extern uint8_t _end; // first byte after the variables

// Runs before main() and only exists in sketches that call unusedMemory().
// It fills the free memory with a pattern, which the stack then overwrites.
extern "C" void niboPaintMemory() __attribute__((naked, used, section(".init3")));
void niboPaintMemory()
{
    asm volatile(
        "ldi r30, lo8(_end)\n"
        "ldi r31, hi8(_end)\n"
        "ldi r24, 0xa5\n"
        "ldi r25, hi8(__stack)\n"
        "1: st Z+, r24\n"
        "cpi r30, lo8(__stack)\n"
        "cpc r31, r25\n"
        "brlo 1b\n");
}

uint16_t NiboBurger::unusedMemory()
{
    const uint8_t *p = &_end;
    while (*p == 0xa5 && p < (const uint8_t *)RAMEND) ++p;
    return p - &_end;
}
