/*
 * NiboBurgerLib scripts: a small language to move the robot. BSD licence, see LICENSE.
 *
 *   Script dance(F("4(F200 L90)"));
 *   dance.start();
 *   while (dance.run()) { }
 *
 * F200  forward 200 mm          B200  backward
 * L90   turn left, degrees      R90   turn right
 * U500  forward until something is ahead, at most 500 mm
 * V80   speed for F, B and U in mm/s
 * W500  wait 500 ms             P     wait until a button is pressed and released
 * N5    show a number on the LEDs, 0 to 15
 * X     end of the program
 * 4( )  repeat four times, 0( ) forever
 * ?( )  only if something is ahead, !( ) only if not
 *
 * Without a number: 100 mm, 90 degrees, 1000 ms. Spaces and small letters are
 * allowed. Repeats may contain others, up to four deep.
 */
#ifndef NIBO_SCRIPT_H
#define NIBO_SCRIPT_H

#include "NiboBurgerLib.h"

namespace NiboBurger {

class Script {
public:
    explicit Script(const __FlashStringHelper *text)
        : program(reinterpret_cast<const char *>(text)), flash(true) {} // F() works inside functions
    explicit Script(const char *text) : program(text), flash(false) {} // must stay in memory

    void start();
    bool run(); // call continuously, false at the end
    void cancel();

    /* A movement was blocked or the text has a mistake, see position(). */
    bool failed() const { return bad; }
    bool mistake() const { return wrong; }
    uint8_t position() const { return at; } // character where it stopped, counted from 0

private:
    static const uint8_t Depth = 4;
    struct Loop {
        uint8_t begin;
        uint8_t left; // passes to go, 0 is forever
    };
    enum Waiting : uint8_t { Nothing, Movement, Obstacle, Pause, Button };

    const char *program;
    unsigned long pauseStart = 0;
    uint16_t pauseLength = 0;
    int16_t speed = DefaultSpeed;
    Loop loops[Depth];
    uint8_t depth = 0, at = 0;
    Waiting waiting = Nothing;
    bool flash, active = false, bad = false, wrong = false;

    char look() const;
    bool skipBlock();
    bool fail(bool text);
    bool finished();
    bool step();
};

constexpr uint8_t ScriptSize = 48; // with the zero at the end

/* Keep a script in EEPROM. False if it is too long. */
bool saveScript(const char *text);
bool loadScript(char (&text)[ScriptSize]);

} // namespace NiboBurger

#endif
