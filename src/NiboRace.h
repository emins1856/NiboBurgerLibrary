/*
 * NiboBurgerLib racing: lap timer, driving profiles and stored results.
 * BSD licence, see LICENSE.
 *
 * Track: a closed dark line. The start is a strip of the same tape across the
 * line, wide enough to cover all three floor sensors.
 */
#ifndef NIBO_RACE_H
#define NIBO_RACE_H

#include "NiboBurgerLib.h"
#include "NiboDetail.h"

namespace NiboBurger {

/* ---- Timing ----------------------------------------------------------- */

/* All LEDs on, then one goes out per second. Returns at the start signal. */
void startCountdown();

/*
 * Measures laps from strip to strip. Call update() continuously while driving.
 * The sensors are read about every 8 ms, which limits the resolution.
 */
class LapTimer {
public:
    /* Ignore further strips and crossings for this distance. */
    explicit LapTimer(uint16_t shortestLap = 300) : shortest(shortestLap) {}

    void start();  // forget all laps, the next strip starts the clock
    bool update(); // true once after each completed lap

    uint8_t laps() const { return count; }
    bool running() const { return started; }
    unsigned long last() const { return lastTime; } // ms
    unsigned long best() const { return bestTime; } // ms, 0 without a lap
    unsigned long current() const { return started ? millis() - since : 0; }

    uint16_t lapDistance() const { return lastDistance; } // mm, from the wheels
    uint16_t distance() const;                            // mm in this lap

    /*
     * Turning of the last lap in degrees. A closed track without crossing
     * itself must give 360 or -360, a figure of eight 0. The difference is the
     * error of the odometry: calibration, wheel slip and encoder errors.
     */
    int16_t lapTurn() const { return lastTurn; }

private:
    unsigned long since = 0, lastTime = 0, bestTime = 0;
    uint16_t shortest;
    uint16_t lastDistance = 0;
    int16_t lastTurn = 0;
    int16_t startLeft = 0, startRight = 0;
    uint8_t count = 0;
    bool started = false, onStrip = false;

    void begin(int16_t left, int16_t right);
};

/* ---- Racing ------------------------------------------------------------ */

struct RaceProfile {
    uint8_t power;     // percent of the full motor power, 30 to 100
    uint8_t gain;      // steering for the distance from the line, percent
    uint8_t damping;   // damping against oscillation, percent. Try 50 to 100
};

constexpr RaceProfile CarefulProfile = {60, 120, 0};
constexpr RaceProfile SportProfile = {80, 120, 0};
constexpr RaceProfile FastProfile = {100, 120, 0};

/*
 * Follows a line at high speed. followLine() holds exact speeds, which costs
 * power reserves. The racer drives the outer wheel with constant power and
 * steers with the inner one. The speed then depends on motors and battery.
 *
 * At sharp corners and gaps it searches like followLine(). Stops if that does not
 * help, if the robot is lifted or if the wheels stop turning.
 */
class LineRacer {
public:
    explicit LineRacer(const RaceProfile &chosen) : profile(chosen) {}

    void start(); // forget the laps
    bool run();   // call continuously, false after stopping by itself
    bool lapCompleted(); // true once per lap

    void setProfile(const RaceProfile &chosen) { profile = chosen; }
    LapTimer timer;

private:
    RaceProfile profile;
    uint16_t lastSeen = 0, lastStep = 0, lastTurning = 0;
    int16_t positions[3] = {0, 0, 0};
    int16_t ticksLeft = 0, ticksRight = 0;
    detail::LineSearch search;
    bool lap = false, active = false;

    bool give(int16_t steer);
    bool fail();
};

/* ---- Results in EEPROM -------------------------------------------------- */

/*
 * The robot keeps its last 14 results, also when a new sketch is uploaded, as
 * long as the EESAVE fuse is set. tools/nibo_results.py copies them to a PC
 * over the USB cable.
 */
struct Result {
    uint16_t run;     // counts up for the life of the robot
    uint16_t time;    // 1/100 s
    int16_t detail;   // free value, for example the final error in mm
    uint8_t course;   // 1 to 254, see docs/Competition.md
    uint8_t robot;    // number of the robot or team
};

constexpr uint8_t MaxResults = 14;

/* Standard courses. Use 100 to 254 for your own ones. */
enum Course : uint8_t { CourseSprint = 1, CourseLine = 2, CourseGrid = 3, CourseMaze = 4 };

bool setRobotNumber(uint8_t number); // 0 to 254, stored
bool saveResult(uint8_t course, unsigned long ms, int16_t detail = 0);
uint8_t resultCount();
bool readResult(uint8_t index, Result &result); // 0 is the newest
unsigned long bestResult(uint8_t course);       // ms, 0 without a result
void clearResults();                            // run numbers go on

} // namespace NiboBurger

#endif
