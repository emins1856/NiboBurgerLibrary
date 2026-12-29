// A list of movements runs in the background while the LEDs keep blinking.
// A: start, any button during the show: stop.
#include <NiboBurgerLib.h>
using namespace NiboBurger;

const Move dance[] = {
    Move::distance(150),
    Move::turn(360),
    Move::arc(100, 180), // half a circle to the left
    Move::wait(500),
    Move::arc(100, -180),
    Move::distance(-150, 100), // backward, 100 mm/s
};
MoveSequence show(dance);
Every blink(150);
uint8_t light;

void setup()
{
    begin();
}

void loop()
{
    const char event = readButtonEvent();
    if (show.run()) {
        if (blink.due()) {
            light = light % 4 + 1;
            setLeds(light == 1, light == 2, light == 3, light == 4);
        }
        if (event >= 'A' && event <= 'C') show.cancel();
    } else {
        const bool blocked = show.failed();
        setLeds(blocked, blocked, blocked, blocked);
        if (event == 'a') {
            delay(500);
            show.start();
        }
    }
}
