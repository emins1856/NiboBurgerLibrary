// Show the supply voltage as a bar on the four LEDs.
#include <NiboBurgerLib.h>
using namespace NiboBurger;

// The original library stops the robot below 3700 mV. Four fresh
// rechargeable cells read higher. Adjust the range to your batteries.
const uint16_t EmptyMillivolts = 3700;
const uint16_t FullMillivolts = 4700;

Smoother<4> voltage; // averages away the small jumps between readings

void setup()
{
    beginLeds();
    beginAnalog();
}

void loop()
{
    // Smoother takes values up to 1023, so count in steps of 10 mV.
    const uint16_t millivolts = voltage.add(batteryMillivolts() / 10) * 10;

    if (millivolts < EmptyMillivolts) {
        // Blink all LEDs: time to charge.
        const bool on = millis() % 500 < 250;
        setLeds(on, on, on, on);
    } else {
        showLevel(millivolts - EmptyMillivolts, FullMillivolts - EmptyMillivolts);
    }
    delay(20);
}
