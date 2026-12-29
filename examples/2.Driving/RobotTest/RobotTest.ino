// The robot measures itself. The result is a report on the PC.
//
// A: WHEELS LIFTED. Speed of both motors at 16 power settings, 30 s.
// B: ON THE FLOOR, bright, 1 m free ahead and 30 cm on all sides. Sensors,
//    start and braking, 50 cm forward and back, motor calibration, a quarter
//    turn, 50 s.
// All LEDs on, then one goes out per second: hands away. Any button stops it.
// LED 1: A is stored, LED 2: B is stored, LED 4: stopped or something is wrong.
//
// Then connect the USB cable and run on the PC:
//   python nibo_results.py report --out robot_test.md
#include <NiboDiagnostics.h>
#include <NiboRace.h>
#include <NiboRecorder.h>
using namespace NiboBurger;

const uint8_t Label = 1; // tells the PC tool what the values mean

// Position of the values. The PC tool uses the same list.
enum Field : uint8_t {
    Version, Done, BatteryRest, BatteryLow,
    Curve = 4,    // ticks per second, left and right, 8 x forward, 8 x backward
    Sensors = 36, // 7 sensors, each with its infrared light off and on
    Step = 50,    // time in ms of the first 20 ticks after switching on, left and right
    Coast = 90,   // ticks after switching off
    Motors = 92,  // friction and top speed, both left and right
    Moves = 96,   // two moves: ticks left, right, duration in ms, lag in mm
    Turn = 104,   // ticks left and right
    Fields = 106
};

Recorder data;

bool pressed()
{
    const uint8_t state = buttons();
    return state && !(state & ButtonsUnstable);
}

// Wait and watch the battery. False if a button is pressed.
bool watch(uint16_t ms)
{
    const unsigned long start = millis();
    while (millis() - start < ms) {
        const uint16_t battery = batteryMillivolts();
        if (battery && battery < (uint16_t)data.value(BatteryLow)) data.set(BatteryLow, battery);
        if (pressed()) return false;
    }
    return true;
}

// Ticks since the last call.
void ticks(int16_t &left, int16_t &right)
{
    readTicks(left, right, true);
}

bool testLifted()
{
    uint8_t field = Curve;
    for (int8_t way = 1; way >= -1; way -= 2) {
        for (uint8_t step = 1; step <= 8; ++step) {
            int16_t left, right;
            setMotorPwm(way * 125 * step, way * 125 * step);
            if (!watch(400)) return false; // until the speed is constant
            ticks(left, right);
            if (!watch(1000)) return false;
            ticks(left, right);
            data.set(field++, left);
            data.set(field++, right);
            // At this power, every working motor turns.
            if (step >= 6 && (abs(left) < 5 || abs(right) < 5)) return false;
        }
        stopMotors(); // stand still before the direction changes
        if (!watch(700)) return false;
    }
    return true;
}

bool testMove(int16_t mm, uint8_t field)
{
    int16_t left, right, lag = 0;
    ticks(left, right);
    const unsigned long start = millis();
    startDistance(mm);
    while (isMoving()) {
        const DriveStatus status = driveStatus();
        lag = max(lag, max(status.lagLeft, status.lagRight));
        if (pressed()) return false;
    }
    const bool arrived = driveState() == DriveDone;
    data.set(field + 2, millis() - start);
    data.set(field + 3, lag);
    if (!watch(500)) return false;
    ticks(left, right);
    data.set(field, left);
    data.set(field + 1, right);
    return arrived;
}

bool testFloor()
{
    const uint8_t slots[] = {ANALOG_FLL, ANALOG_FL, ANALOG_FR, ANALOG_FRR,
                             ANALOG_BL, ANALOG_BC, ANALOG_BR};
    for (uint8_t i = 0; i < 7; ++i) {
        data.set(Sensors + 2 * i, readAnalog(slots[i], ANALOG_PASSIVE));
        data.set(Sensors + 2 * i + 1, readAnalog(slots[i], ANALOG_ACTIVE));
    }

    // Constant power, without the controller: how fast does the robot react?
    for (uint8_t i = 0; i < 40; ++i) data.set(Step + i, 0);
    int16_t left, right;
    ticks(left, right);
    const unsigned long start = millis();
    setMotorPwm(600, 600);
    uint8_t seenLeft = 0, seenRight = 0;
    unsigned long now;
    while ((now = millis() - start) < 1500 && (seenLeft < 20 || seenRight < 20)) {
        readTicks(left, right);
        if (seenLeft < 20 && left > seenLeft) data.set(Step + 2 * seenLeft++, now);
        if (seenRight < 20 && right > seenRight) data.set(Step + 1 + 2 * seenRight++, now);
        if (pressed()) return false;
    }
    stopMotors();
    ticks(left, right);
    if (!watch(700)) return false;
    ticks(left, right);
    data.set(Coast, left);
    data.set(Coast + 1, right);

    // The same distance before and after the motor calibration.
    if (!testMove(500, Moves) || !driveDistance(-500)) return false;
    if (!calibrateMotors()) return false;
    const MotorReport motors = motorReport();
    data.set(Motors, motors.frictionLeft);
    data.set(Motors + 1, motors.frictionRight);
    data.set(Motors + 2, motors.topSpeedLeft);
    data.set(Motors + 3, motors.topSpeedRight);
    if (!testMove(500, Moves + 4)) return false;

    ticks(left, right);
    if (!turn(90) || !watch(500)) return false;
    ticks(left, right);
    data.set(Turn, left);
    data.set(Turn + 1, right);
    return true;
}

void setup()
{
    begin();
    // Continue an earlier test, so that A and B end up in one report.
    if (!data.load() || data.label() != Label || data.count() != Fields) {
        data.start(1, 1, Label);
        while (data.count() < Fields) data.add(0);
        data.set(Version, 1);
    }
    setLed(1, data.value(Done) & 1);
    setLed(2, data.value(Done) & 2);
}

void loop()
{
    const uint8_t button = waitForButton();
    if (button != ButtonA && button != ButtonB) return;
    const uint8_t part = button == ButtonA ? 1 : 2;

    startCountdown();
    data.set(BatteryRest, batteryMillivolts());
    data.set(BatteryLow, batteryMillivolts());
    data.set(Done, data.value(Done) & ~part); // until it succeeds
    setDriveTimeout(2000);                    // motors off if the sketch hangs
    const bool ok = part == 1 ? testLifted() : testFloor();
    stopMotors();
    if (ok) data.set(Done, data.value(Done) | part);
    const bool stored = data.save(); // also after an error, to find the reason

    setLeds(data.value(Done) & 1, data.value(Done) & 2, false, !ok || !stored);
    while (buttons()) {} // released again after an emergency stop
    while (readButtonEvent()) {}
}
