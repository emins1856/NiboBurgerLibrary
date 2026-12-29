// Program the robot with its buttons, without a computer.
//
// A: 100 mm forward, B: quarter turn left, C: quarter turn right.
// Three seconds after the last press the robot runs the program. After that,
// press A to run it again, or B to enter a new one.
#include <NiboBurgerLib.h>
using namespace NiboBurger;

const uint8_t MaxMoves = 20;
Move moves[MaxMoves];
uint8_t count;

void enter()
{
    count = 0;
    unsigned long last = millis();
    while (count < MaxMoves && (!count || millis() - last < 3000)) {
        const char event = readButtonEvent();
        if (event == 'a') {
            moves[count++] = Move::distance(100);
        } else if (event == 'b') {
            moves[count++] = Move::turn(90);
        } else if (event == 'c') {
            moves[count++] = Move::turn(-90);
        } else {
            continue;
        }
        last = millis();
        showNumber(count); // binary
    }
}

void setup()
{
    begin();
    enter();
}

void loop()
{
    MoveSequence sequence(moves, count);
    sequence.start();
    while (sequence.run()) {
        showNumber(sequence.step());
    }
    setLeds(true, sequence.failed(), sequence.failed(), true);

    const uint8_t button = waitForButton();
    setLeds(false, false, false, false);
    delay(500);
    if (button == ButtonB) enter();
}
