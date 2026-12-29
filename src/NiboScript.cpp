/* Interpreter for scripts. BSD licence, see LICENSE. */
#include "NiboScript.h"
#include "niboburger/storage.h"
#include <avr/pgmspace.h>
#include <string.h>

using namespace NiboBurger;

namespace {
constexpr uint32_t Record = STORAGE_ENTRY(0x4e, 0x06, 1, ScriptSize);
}

char Script::look() const
{
    const char c = flash ? pgm_read_byte(program + at) : program[at];
    return c >= 'a' && c <= 'z' ? c - 32 : c;
}

void Script::start()
{
    at = depth = 0;
    speed = DefaultSpeed;
    waiting = Nothing;
    active = true;
    bad = wrong = false;
    stopMotors(); // clears the result of an earlier movement
}

void Script::cancel()
{
    if (active) stop();
    active = false;
}

bool Script::fail(bool text)
{
    stopMotors();
    active = false;
    bad = true;
    wrong = text;
    return false;
}

// Jump behind the bracket that closes the current block.
bool Script::skipBlock()
{
    for (uint8_t open = 1; open; ++at) {
        const char c = look();
        if (!c || at == 255) return false;
        if (c == '(') ++open;
        if (c == ')') --open;
    }
    return true;
}

// True when the last command has ended.
bool Script::finished()
{
    // Read it once: the drive interrupt can change it at any time.
    const DriveState state = driveState();
    switch (waiting) {
    case Obstacle:
        if (state == DriveMoving && obstacleAhead()) stop();
        if (state == DriveIdle) break; // stopped in front of something
        // fall through
    case Movement:
        if (state == DriveMoving || state == DriveSpeed) return false;
        if (state != DriveDone) return fail(false);
        break;
    case Pause:
        if (millis() - pauseStart < pauseLength) return false;
        break;
    case Button: {
        const char event = readButtonEvent();
        if (event != 'a' && event != 'b' && event != 'c') return false;
        break;
    }
    case Nothing:
        break;
    }
    waiting = Nothing;
    return true;
}

bool Script::run()
{
    if (active && finished()) step();
    return active;
}

bool Script::step()
{
    while (look() == ' ' || look() == '\n' || look() == '\r' || look() == ',') ++at;
    if (at >= 250) return fail(true); // positions have 8 bits
    const uint8_t begin = at;
    char command = look();

    if (command >= '0' && command <= '9') { // repeat
        uint16_t count = 0;
        while (command >= '0' && command <= '9') {
            count = count * 10 + (command - '0');
            if (count > 255) return fail(true);
            ++at;
            command = look();
        }
        if (command != '(' || depth == Depth) return fail(true);
        ++at;
        loops[depth].begin = at;
        loops[depth].left = count;
        ++depth;
        return true;
    }
    if (!command) {
        if (depth) return fail(true); // a bracket is missing
        return active = false;
    }
    ++at;
    if (command == ')') {
        if (!depth) {
            at = begin;
            return fail(true);
        }
        Loop &loop = loops[depth - 1];
        if (loop.left == 1) {
            --depth;
        } else {
            if (loop.left) --loop.left;
            at = loop.begin;
        }
        return true;
    }
    if (command == '?' || command == '!') {
        if (look() != '(' || depth == Depth) return fail(true);
        ++at;
        if (obstacleAhead() != (command == '?')) return skipBlock() || fail(true);
        loops[depth].begin = at;
        loops[depth].left = 1;
        ++depth;
        return true;
    }

    // All other commands may have a number.
    uint16_t number = 0;
    bool given = false;
    for (char c; (c = look()) >= '0' && c <= '9'; ++at) {
        given = true;
        number = number * 10 + (c - '0');
        if (number > 3000) return fail(true);
    }
    const int16_t length = given ? number : 100, angle = given ? number : 90;
    waiting = Movement;
    switch (command) {
    case 'F': startDistance(length, speed); break;
    case 'B': startDistance(-length, speed); break;
    case 'L': startTurn(angle); break;
    case 'R': startTurn(-angle); break;
    case 'U':
        waiting = Obstacle;
        if (obstacleAhead()) {
            stopMotors();
        } else {
            startDistance(length, speed);
        }
        break;
    case 'W':
        waiting = Pause;
        pauseStart = millis();
        pauseLength = given ? number : 1000;
        break;
    case 'P':
        waiting = Button;
        while (readButtonEvent()) { // forget earlier ones
        }
        break;
    case 'V':
        if (!number) return fail(true);
        speed = number;
        waiting = Nothing;
        break;
    case 'N':
        showNumber(number);
        waiting = Nothing;
        break;
    case 'X':
        return active = false;
    default:
        at = begin;
        return fail(true);
    }
    return true;
}

bool NiboBurger::saveScript(const char *text)
{
    char padded[ScriptSize];
    if (strlen(text) >= ScriptSize) return false;
    strncpy(padded, text, ScriptSize); // fills the rest with zeros
    return storage_write(Record, padded);
}

bool NiboBurger::loadScript(char (&text)[ScriptSize])
{
    if (!storage_read(Record, text)) {
        text[0] = 0;
        return false;
    }
    text[ScriptSize - 1] = 0;
    return true;
}
