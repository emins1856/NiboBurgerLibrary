/* Buttons, battery and sensor readings. BSD licence, see LICENSE. */
#include "NiboBurgerLib.h"
#include "niboburger/base.h"
#include "niboburger/key.h"

void NiboBurger::beginAnalog()
{
    analog_init();
}

bool NiboBurger::analogUpdated()
{
    return analog_has_update();
}

uint8_t NiboBurger::buttons()
{
    return key_get_state();
}

char NiboBurger::readButtonEvent()
{
    return key_get_char();
}

char NiboBurger::readButtonPress(uint16_t longMs)
{
    static char held; // capital letter, 0 if none or already reported
    static uint16_t since;
    const char event = readButtonEvent();
    if (event >= 'A' && event <= 'C') {
        held = event;
        since = millis();
    } else if (event && held == event - ('a' - 'A')) {
        held = 0;
        return event;
    } else if (held && (uint16_t)((uint16_t)millis() - since) >= longMs) {
        const char result = held;
        held = 0; // the release does not count any more
        return result;
    }
    return 0;
}

uint8_t NiboBurger::waitForButton()
{
    beginAnalog();
    while (buttons()) {
        yield();
    }
    uint8_t pressed;
    do {
        yield();
        pressed = buttons();
    } while (!pressed || (pressed & ButtonsUnstable));
    while (buttons()) {
        yield();
    }
    // The press is handled, so do not report it again as events.
    while (readButtonEvent()) {
    }
    return pressed;
}

uint16_t NiboBurger::readAnalog(uint8_t channel, uint8_t mode)
{
    if (channel >= ANALOG_CNT) {
        return 0;
    }
    return analog_getValueExt(channel, mode);
}

uint16_t NiboBurger::batteryMillivolts()
{
    return nibo_getMillivolt();
}

bool NiboBurger::batteryBelow(uint16_t minimumMillivolts)
{
    uint16_t millivolts = batteryMillivolts();
    return millivolts != 0 && millivolts < minimumMillivolts;
}
