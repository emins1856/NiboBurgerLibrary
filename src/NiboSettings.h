/*
 * NiboBurgerLib settings: change numbers of a sketch with the three buttons,
 * without a PC. BSD licence, see LICENSE.
 *
 *   Setting list[] = {
 *       {30, 10, 4},   // speed: starts at 30, 16 steps of 10, now step 4 = 70
 *       {50, 10, 7},   // gain
 *   };
 *   Settings settings(list, 1);  // 1: number of this sketch, see below
 *
 *   settings.load();             // in setup(), after begin()
 *   settings.edit();             // when you want to change them
 *   followLine(list[0].value(), list[1].value());
 *
 * edit() shows which setting is next: the LED with its number blinks twice (two
 * LEDs from the fifth on). Then the LEDs show the step from 0 to 15 as a binary
 * number. B is one less, C one more, A goes on. After the last one it stores all.
 */
#ifndef NIBO_SETTINGS_H
#define NIBO_SETTINGS_H

#include "NiboBurgerLib.h"

namespace NiboBurger {

struct Setting {
    int16_t low;  // value of step 0
    int16_t size; // of one step
    uint8_t step; // 0 to 15

    int16_t value() const { return low + size * step; }
};

class Settings {
public:
    /*
     * sketch: any number from 0 to 254. Values are only loaded by a sketch with
     * the same number, so that different sketches do not mix them up.
     */
    template <size_t Count>
    Settings(Setting (&settings)[Count], uint8_t sketch) : list(settings), count(Count), number(sketch)
    {
        static_assert(Count <= 7, "Up to seven settings");
    }

    void edit(); // waits for the buttons, stops the motors
    bool save() const;
    bool load(); // false if nothing was stored, the values then stay the same

private:
    Setting *list;
    uint8_t count;
    uint8_t number;
};

} // namespace NiboBurger

#endif
