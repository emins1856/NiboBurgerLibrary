// Send all readings as text, 9600 baud.
//
// The USB socket only programs the robot. To see this output, connect a
// serial adapter to extension port X13 (RXD, TXD, ground).
#include <NiboBurgerLib.h>
using namespace NiboBurger;

void show(const __FlashStringHelper *name, int16_t value)
{
    Serial.print(name);
    Serial.print(value);
}

void setup()
{
    begin();
    Serial.begin(9600);
}

void loop()
{
    int16_t left, right;
    readTicks(left, right);

    show(F("mV:"), batteryMillivolts());
    show(F(" irL:"), irLeft());
    show(F(" irR:"), irRight());
    show(F(" floorL:"), readSurface(SURFACE_L));
    show(F(" floorC:"), readSurface(SURFACE_C));
    show(F(" floorR:"), readSurface(SURFACE_R));
    show(F(" ticksL:"), left);
    show(F(" ticksR:"), right);
    Serial.print(F(" color:"));
    Serial.println(colorName(detectColor()));
    delay(250);
}
