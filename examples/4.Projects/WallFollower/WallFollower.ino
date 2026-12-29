// Follow a wall around inner and outer corners.
//
// Needs IR bricks in all four front slots. Put the robot parallel to the wall,
// about 50 mm away. A: the wall is on the left, C: it is on the right.
// The robot learns the reading at this distance and then keeps it.
// Any button stops. LED 4: no wall seen, move the robot closer.
#include <NiboBurgerLib.h>
using namespace NiboBurger;

void setup()
{
    begin();
    setDriveTimeout(500); // stop if the loop below ever hangs
}

void loop()
{
    const uint8_t button = waitForButton();
    const uint8_t side = button == ButtonC ? ObstacleRight : ObstacleLeft;
    delay(1000); // time to take your hand away

    const uint16_t level = wallLevel(side);
    const bool usable = level >= 8;
    setLeds(side == ObstacleLeft, false, side == ObstacleRight, !usable);
    if (!usable) return;

    while (followWall(side, level) && !buttons()) {
    }
    stop();
    while (buttons()) {
    }
}
