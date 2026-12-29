/* Lists of movements that run in the background. BSD licence, see LICENSE. */
#include "NiboBurgerLib.h"

using namespace NiboBurger;

void MoveSequence::start()
{
    next = 0;
    active = true;
    bad = false;
    pausing = false;
    stopMotors(); // clears the result of an earlier movement
}

void MoveSequence::cancel()
{
    if (active) {
        active = false;
        stop();
    }
}

bool MoveSequence::run()
{
    if (!active) return false;
    if (pausing) {
        if (millis() - pauseStart < pauseLength) return true;
        pausing = false;
    } else if (next) {
        const DriveState state = driveState();
        if (state == DriveMoving) return true;
        if (state != DriveDone) { // blocked, too slow or replaced by a command
            active = false;
            bad = true;
            return false;
        }
    }
    if (next >= count) {
        active = false;
        return false;
    }
    const Move &move = moves[next++];
    switch (move.type) {
    case Move::Distance:
        startDistance(move.value, move.extra);
        break;
    case Move::Turn:
        startTurn(move.value, move.extra);
        break;
    case Move::Arc:
        startArc(move.extra, move.value);
        break;
    case Move::Wait:
        pausing = true;
        pauseStart = millis();
        pauseLength = move.value;
        break;
    }
    return true;
}
