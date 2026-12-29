// Two robots talk with infrared light. EXPERIMENTAL, the range is not known yet.
//
// Load this sketch onto both robots and let them face each other, about 10 cm
// apart. A, B and C send the numbers 1, 2 and 3. The other robot shows the number
// and answers with the same number plus 8. LED 4 at the sender: answer received.
#include <NiboLink.h>
using namespace NiboBurger;

// Send until the other robot answers. False after eight attempts.
bool talk(uint8_t number)
{
    for (uint8_t attempt = 0; attempt < 8; ++attempt) {
        sendMessage(number);
        uint8_t answer;
        if (receiveMessage(answer, 100) && answer == number + 8) return true;
        delay(20 + attempt * 7); // in case both robots send at the same time
    }
    return false;
}

void setup()
{
    beginLeds();
    beginAnalog();
}

void loop()
{
    const char event = readButtonEvent();
    if (event == 'A' || event == 'B' || event == 'C') {
        const uint8_t number = event - 'A' + 1;
        showNumber(number);
        if (talk(number)) showNumber(number + 8);
    }

    uint8_t number;
    if (receiveMessage(number, 150) && number < 8) {
        showNumber(number);
        delay(10);
        sendMessage(number + 8);
    }
    delay(40); // time to read the buttons
}
