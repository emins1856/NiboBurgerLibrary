// Arcs: drive an S-curve and come back. Press any button to start.
#include <NiboBurgerLib.h>
using namespace NiboBurger;

void setup()
{
    begin();
    setAcceleration(200); // mm/s per second, gentler than the default
}

void loop()
{
    waitForButton();
    delay(500);

    driveArc(150, 90);  // radius 150 mm, 90 degrees to the left
    driveArc(150, -90); // the same to the right
    turn(180);
    driveArc(150, 90);
    driveArc(150, -90);
    turn(180);
}
