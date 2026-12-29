/*
 * NiboBurgerLib: beginner-friendly control of the NIBO Burger robot.
 * Copyright (c) 2026 NiboBurgerLib contributors. BSD licence, see LICENSE.
 *
 *   #include <NiboBurgerLib.h>
 *   using namespace NiboBurger;
 *
 *   void setup() {
 *     begin();
 *     waitForButton();
 *     driveDistance(200);   // 200 mm forward
 *     turn(90);             // quarter turn to the left
 *   }
 *   void loop() {}
 *
 * Lengths are millimetres, speeds millimetres per second, angles degrees.
 */
#ifndef NIBO_BURGER_LIB_H
#define NIBO_BURGER_LIB_H

#include <Arduino.h>
#include "NiboRoboLibBurger.h"
#include "niboburger/motion.h"

namespace NiboBurger {

/* Start LEDs, buttons, sensors and drive. The motors stay off. */
void begin();

/* ---- LEDs ------------------------------------------------------------ */

/* Show 0 to 15 in binary. LED 1 counts 1, LED 2 counts 2, then 4 and 8. */
void showNumber(uint8_t number);

/* Use the LEDs as a bar from no LED (zero) to four LEDs (full). */
void showLevel(uint16_t value, uint16_t full);

/* ---- Buttons --------------------------------------------------------- */

/* Wait for a press and release. Returns ButtonA, ButtonB, ButtonC. */
uint8_t waitForButton();

/*
 * One button with two meanings, without waiting. Returns 'a', 'b' or 'c' after a
 * short press and 'A', 'B' or 'C' once a button is held for longMs. 0 if nothing
 * happened. Call it continuously and do not mix it with readButtonEvent().
 */
char readButtonPress(uint16_t longMs = 700);

/* ---- Driving --------------------------------------------------------- */

constexpr int16_t DefaultSpeed = 70;     // mm/s, about half of full speed
constexpr int16_t DefaultTurnSpeed = 50; // mm/s of each wheel

enum DriveState : uint8_t {
    DriveIdle = MOTION_IDLE,       // stopped, or direct PWM
    DriveSpeed = MOTION_SPEED,     // running at a set speed
    DriveMoving = MOTION_MOVE,     // distance, turn or arc in progress
    DriveDone = MOTION_DONE,       // last movement completed
    DriveStalled = MOTION_STALLED, // a wheel was blocked, motors off
    DriveTimeout = MOTION_TIMEOUT  // movement or next command took too long
};

/* Drive at a constant speed until the next command. Negative is backward. */
void setSpeed(int16_t left, int16_t right);
inline void setSpeed(int16_t both)
{
    setSpeed(both, both);
}

/* Slow down smoothly. stopMotors() stops at once. */
void stop();

/* Complete a movement, then return. False if blocked or timed out. */
bool driveDistance(int16_t mm, int16_t speed = DefaultSpeed);
bool turn(int16_t degrees, int16_t speed = DefaultTurnSpeed); // + is left
bool driveArc(int16_t radius, int16_t degrees, int16_t speed = DefaultSpeed);

/* Start the same movements and return immediately. */
void startDistance(int16_t mm, int16_t speed = DefaultSpeed);
void startTurn(int16_t degrees, int16_t speed = DefaultTurnSpeed);
void startArc(int16_t radius, int16_t degrees, int16_t speed = DefaultSpeed);

/* True while a started movement is in progress. */
bool isMoving();

/* Wait for a started movement. False if blocked or timed out. */
bool waitForMove();

DriveState driveState();

/*
 * Drive until condition() is true, for example driveUntil(obstacleAhead) or
 * driveUntil(lineVisible), then stop. False if that does not happen within
 * "maximum" mm or a wheel is blocked.
 */
bool driveUntil(bool (*condition)(), int16_t maximum = 1000, int16_t speed = DefaultSpeed);

/* Speed ramp in mm/s per second. The default is about 280. */
void setAcceleration(uint16_t acceleration);

/*
 * Safety for sketches that send new speeds all the time: the motors switch off
 * if setSpeed(), followLine() or setMotorPwm() is not called again within this
 * time. 0 switches the check off, which is the default.
 */
void setDriveTimeout(uint16_t ms);

/*
 * Encoder ticks for one metre straight ahead, and for a full turn on the spot
 * (left plus right wheel). The defaults come from the original library for the
 * 125:1 gearing. Returns false for impossible values.
 */
bool setDriveCalibration(uint16_t ticksPerMeter, uint16_t ticksPerTurn);
void driveCalibration(uint16_t &ticksPerMeter, uint16_t &ticksPerTurn);

/*
 * Measure both values with dark lines on a bright floor, after calibrateBlack()
 * and calibrateWhite(). See the AutoCalibration example.
 * calibrateDistance: drives across two parallel lines, "mm" apart.
 * calibrateTurn: turns about three and a half times above a long line
 * that passes below the middle of the axle.
 */
bool calibrateDistance(uint16_t mm);
bool calibrateTurn();

/* Store the drive calibration in EEPROM. begin() loads it again. */
bool saveDriveCalibration();
bool loadDriveCalibration();

/*
 * Measure both motors. The robot drives about 50 cm forward and back again, so
 * it needs free space. The controller then gives each motor the power it needs,
 * which reduces the lag and the deviation when speeds change. Repeat it after
 * changes to the robot. The result depends on the battery charge.
 */
bool calibrateMotors();
bool saveMotors(); // EEPROM, use loadMotors() after begin()
bool loadMotors();

/* Only meaningful after calibrateMotors() or loadMotors() succeeded. */
struct MotorReport {
    uint16_t frictionLeft, frictionRight; // PWM needed to overcome friction
    uint16_t topSpeedLeft, topSpeedRight; // mm/s at full power, calculated
    int8_t imbalance;                     // percent, positive if left is faster
};
MotorReport motorReport();

/* Controller gains: PWM per tick, PWM/s per tick, PWM per tick/s. */
inline void setDriveGains(uint8_t kp, uint8_t ki, uint8_t feedForward)
{
    motion_set_gains(kp, ki, feedForward);
}

/* ---- Position estimate from the wheels -------------------------------- */

struct Pose {
    int16_t x;       // mm, forward from the start
    int16_t y;       // mm, left of the start
    int16_t heading; // degrees, -180 to 179, left turns count up
};

void resetPose();

/* Correct the estimate at a known place, for example a crossing. */
void setPose(int16_t x, int16_t y, int16_t heading);

/* The estimate runs in the background from the first call of either function. */
Pose updatePose();

/* ---- Navigation, in the coordinates of the position estimate ---------- */

int16_t headingTo(int16_t x, int16_t y);   // direction of a point, degrees
uint16_t distanceTo(int16_t x, int16_t y); // mm

/*
 * Complete a movement, then return. False if blocked or timed out. driveTo()
 * may end with any heading, so use turnTo() when the direction matters.
 */
bool turnTo(int16_t heading, int16_t speed = DefaultTurnSpeed);
bool driveTo(int16_t x, int16_t y, int16_t speed = DefaultSpeed);

/*
 * One steering step towards a point. Call it continuously from loop(). Returns
 * false after arrival, or if a wheel is blocked. The point may move.
 */
bool steerTo(int16_t x, int16_t y, int16_t speed = DefaultSpeed);

struct Waypoint {
    int16_t x, y;
};

/* Drive through all points without stopping in between. */
bool drivePath(const Waypoint *points, uint8_t count, int16_t speed = DefaultSpeed);
template <size_t Count>
bool drivePath(const Waypoint (&points)[Count], int16_t speed = DefaultSpeed)
{
    static_assert(Count < 256, "Too many points");
    return drivePath(points, (uint8_t)Count, speed);
}

/* Drive to a point and around obstacles on the way. False if it gives up. */
bool navigateTo(int16_t x, int16_t y, int16_t speed = DefaultSpeed);

/* ---- Movement lists that run in the background ------------------------ */

struct Move {
    enum Type : uint8_t { Distance, Turn, Arc, Wait };
    int16_t value;
    int16_t extra;
    Type type;

    static constexpr Move distance(int16_t mm, int16_t speed = DefaultSpeed)
    {
        return Move{mm, speed, Distance};
    }
    static constexpr Move turn(int16_t degrees, int16_t speed = DefaultTurnSpeed)
    {
        return Move{degrees, speed, Turn};
    }
    static constexpr Move arc(int16_t radius, int16_t degrees)
    {
        return Move{degrees, radius, Arc};
    }
    static constexpr Move wait(int16_t ms) { return Move{ms, 0, Wait}; }
};

/*
 *   const Move dance[] = {Move::distance(200), Move::turn(90), Move::wait(500)};
 *   MoveSequence show(dance);
 *
 * Call start() once and run() continuously. run() is false at the end.
 */
class MoveSequence {
public:
    template <uint8_t Count>
    constexpr MoveSequence(const Move (&list)[Count]) : moves(list), count(Count) {}
    constexpr MoveSequence(const Move *list, uint8_t length) : moves(list), count(length) {}

    void start();
    bool run();
    void cancel();
    bool failed() const { return bad; }    // a movement was blocked
    uint8_t step() const { return next; }  // 1 during the first movement

private:
    const Move *moves;
    unsigned long pauseStart = 0;
    uint16_t pauseLength = 0;
    uint8_t count;
    uint8_t next = 0;
    bool active = false;
    bool pausing = false;
    bool bad = false;
};

/* ---- Obstacles (IR bricks in the front slots) ------------------------- */

constexpr uint8_t ObstacleLeft = 0x01;
constexpr uint8_t ObstacleRight = 0x02;

/* Reflected IR light, 0 to 1023. Uses the stronger of both slots per side. */
uint16_t irLeft();
uint16_t irRight();

/* One slot: ANALOG_FL, ANALOG_FR (ahead), ANALOG_FLL, ANALOG_FRR (outside). */
uint16_t irLevel(uint8_t slot);

constexpr uint8_t ObstacleLevel = 15;

/* Combination of ObstacleLeft and ObstacleRight, 0 if the way is clear. */
uint8_t obstacles(uint16_t threshold = ObstacleLevel);

/* True if one of the two slots that look straight ahead sees something. */
bool obstacleAhead();

/*
 * Call it with nothing in front of the robot. The readings above are then
 * relative to this clear state. False if something is close. Valid until the next reset.
 */
bool calibrateObstacles();

/* Infrared light from outside, 0 to 1023: sun, light bulb, fire. */
inline uint16_t lightLeft() { return readAnalog(ANALOG_FLL, ANALOG_PASSIVE); }
inline uint16_t lightRight() { return readAnalog(ANALOG_FRR, ANALOG_PASSIVE); }

/* ---- Wall following (IR bricks in all four front slots) --------------- */

/*
 * Put the robot beside the wall at the distance it should keep and read the
 * level. side is ObstacleLeft or ObstacleRight.
 */
uint16_t wallLevel(uint8_t side);

/*
 * One steering step along a wall. Call it continuously from loop(). Handles
 * inner and outer corners. Stops and returns false if the wall is lost for 6 s
 * or a wheel is blocked.
 */
bool followWall(uint8_t side, uint16_t level, int16_t speed = DefaultSpeed);

/*
 * Stand square in front of a wall again, at the same distance as before. Put the
 * robot straight in front of a wall, ideally 30 to 50 mm away, and call
 * learnWallAhead() once. alignToWall() then moves until both forward sensors read
 * the same as they did then. This removes the errors that build up in heading and
 * position, for example in a maze. Both return false without a wall, and
 * alignToWall() also if a wheel is blocked.
 */
bool learnWallAhead(); // valid until the next reset
bool alignToWall();

/* ---- Floor: line and colour (bricks in the three bottom slots) -------- */

/* Learn black, then white, with all three sensors on that surface. */
void calibrateBlack();
bool calibrateWhite(); // false if black and white look almost the same

/* Store a usable calibration in EEPROM. begin() loads it again. */
bool saveCalibration();

/*
 * All sensors take turns, so each is read about every 8 ms. If a sketch needs
 * only the floor or only the front sensors, focusSensors() shortens this to
 * less than 4 ms. The others then read 0, so obstacles are NOT seen with
 * FloorSensors. Buttons and battery still work.
 */
enum SensorFocus : uint8_t { AllSensors, FloorSensors, FrontSensors };
void focusSensors(SensorFocus focus);

/* True if at least one sensor sees a dark line. */
bool lineVisible();

/* -1000 (line under the left sensor) to 1000 (right), 0 is centred. */
int16_t linePosition();

/*
 * One steering step along a dark line. Call it continuously from loop(). Turns
 * on the spot at sharp corners and crosses gaps of up to 50 mm. Stops and returns
 * false where the line ends, or if all sensors stay dark for 1.5 s, for example
 * when the robot is lifted.
 */
bool followLine(int16_t speed = DefaultSpeed, uint8_t gainPercent = 120);

/* ---- Crossings of lines, for tape grids ------------------------------ */

/* True while all three sensors are dark. */
bool lineCrossing();

/*
 * The distance from the floor sensors to the axle differs between robots, so
 * the robot measures it. Place it 30 to 150 mm in front of a line and at a right
 * angle to it. It crosses the line, turns round and reverses.
 */
bool calibrateCrossing();
uint16_t crossingOffset(); // mm, 0 if not measured
bool setCrossingOffset(uint16_t mm);
bool saveCrossingOffset(); // EEPROM, loaded when needed
bool loadCrossingOffset();

/*
 * Follow a line to the next crossing and stop with the axle on it. False if the
 * line ends, a wheel is blocked or the offset is unknown. A branch to one side
 * only is not a crossing, so let the tapes of a grid extend by 50 mm.
 * A condition such as obstacleAhead also stops the robot and returns false.
 */
bool followToCrossing(int16_t speed = DefaultSpeed, bool (*condition)() = nullptr);

/* Turn by about this angle and stop on the line there. False without a line. */
bool turnToLine(int16_t degrees);

/*
 * Drive to a line ahead, at most "maximum" mm, and turn until the robot stands at
 * a right angle to it. This removes the heading error that builds up while
 * driving. The outer floor sensors are then above the near edge of the line, so
 * setPose() can also correct the position.
 */
bool alignToLine(uint16_t maximum = 300);

enum Color : uint8_t {
    ColorUnknown, ColorBlack, ColorWhite, ColorRed, ColorGreen, ColorBlue, ColorYellow
};

/* Compare the floor with the reference colours of the NIBO colour card. */
Color detectColor();
const __FlashStringHelper *colorName(Color color);

/* ---- Helper ----------------------------------------------------------- */

/* Smooths noisy readings. A higher Shift is smoother and slower (1 to 6). */
template <uint8_t Shift = 2> class Smoother {
public:
    uint16_t add(uint16_t reading) // 0 to 1023
    {
        if (!started) {
            started = true;
            sum = reading << Shift;
        }
        sum += reading - (sum >> Shift);
        return value();
    }
    uint16_t value() const { return sum >> Shift; }

private:
    static_assert(Shift >= 1 && Shift <= 6, "Shift must be 1 to 6");
    uint16_t sum = 0;
    bool started = false;
};

/* Middle of the last three readings. Removes single wrong values. */
class Median {
public:
    uint16_t add(uint16_t reading)
    {
        if (!started) {
            started = true;
            a = b = reading;
        }
        const uint16_t c = reading;
        const uint16_t low = a < b ? a : b, high = a < b ? b : a;
        a = b;
        b = c;
        return c < low ? low : c > high ? high : c;
    }

private:
    uint16_t a = 0, b = 0;
    bool started = false;
};

/* Switches on above "high" and off below "low", so it does not flicker. */
class Hysteresis {
public:
    constexpr Hysteresis(uint16_t low, uint16_t high) : low(low), high(high) {}
    bool update(uint16_t reading)
    {
        if (reading > high) on = true;
        if (reading < low) on = false;
        return on;
    }

private:
    uint16_t low, high;
    bool on = false;
};

/* Periodic tasks without delay(): Every blink(500); if (blink.due()) ... */
class Every {
public:
    constexpr explicit Every(uint16_t ms) : period(ms) {}
    bool due()
    {
        const uint16_t now = millis();
        if ((uint16_t)(now - last) < period) return false;
        last = now;
        return true;
    }

private:
    uint16_t period;
    uint16_t last = 0;
};

} // namespace NiboBurger

#endif
