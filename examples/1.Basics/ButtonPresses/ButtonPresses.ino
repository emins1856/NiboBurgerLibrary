// Two functions for every button: count with short presses, reset with a long one.
//
// A short: add 1, B short: subtract 1, A or B long: back to 0.
// The LEDs show the number from 0 to 15 in binary.
#include <NiboBurgerLib.h>
using namespace NiboBurger;

uint8_t number = 0;

void setup()
{
    begin();
}

void loop()
{
    // Small letters are short presses, capital letters are long ones.
    switch (readButtonPress()) {
    case 'a':
        ++number;
        break;
    case 'b':
        --number;
        break;
    case 'A':
    case 'B':
        number = 0;
        break;
    default:
        return; // nothing happened
    }
    number &= 15;
    showNumber(number);
}
