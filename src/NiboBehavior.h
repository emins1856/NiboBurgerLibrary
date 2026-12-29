/*
 * NiboBurgerLib behaviours: two common ways to organize a robot program.
 * BSD licence, see LICENSE.
 */
#ifndef NIBO_BEHAVIOR_H
#define NIBO_BEHAVIOR_H

#include <Arduino.h>

namespace NiboBurger {

/*
 * Behaviours in order of their priority ("subsumption"). Each one is a function
 * that returns true if it wants to control the robot now. The first one wins:
 *
 *   bool escape() { if (!lineVisible()) return false;  setSpeed(-60); return true; }
 *   bool cruise() { setSpeed(80); return true; }
 *   Behavior *const behaviors[] = {escape, cruise};
 *
 *   void loop() { runBehaviors(behaviors); }
 *
 * Returns the index of the active one, or "Count" if there is none.
 */
typedef bool Behavior();

template <size_t Count> uint8_t runBehaviors(Behavior *const (&list)[Count])
{
    static_assert(Count < 256, "Too many behaviours");
    uint8_t active = 0;
    while (active < Count && !list[active]()) ++active;
    return active;
}

/*
 * The state of a program and how long it has been active:
 *
 *   enum { Search, Push };
 *   StateMachine robot(Search);
 *
 *   if (robot.entered()) ...            // true once after each change
 *   if (robot.time() > 2000) robot.go(Push);
 */
class StateMachine {
public:
    explicit StateMachine(uint8_t first) : now(first) {}
    void go(uint8_t next)
    {
        now = next;
        fresh = true;
        since = millis();
    }
    uint8_t state() const { return now; }
    bool entered()
    {
        const bool result = fresh;
        if (fresh) since = millis();
        fresh = false;
        return result;
    }
    unsigned long time() const { return millis() - since; } // ms

private:
    unsigned long since = 0;
    uint8_t now;
    bool fresh = true;
};

} // namespace NiboBurger

#endif
