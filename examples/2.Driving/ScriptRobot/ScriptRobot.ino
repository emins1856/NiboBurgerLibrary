// Move the robot with a short text instead of C++. See docs/Scripts.md.
//
// A: a square. B: drive to an obstacle, turn round and come back.
// C: the script that was stored last. LED 4: mistake in the text or blocked.
//
// With a serial adapter on X13, or in the simulator, send your own script with
// 9600 baud, for example 3(F150 L120). It is stored and starts with C.
#include <NiboScript.h>
using namespace NiboBurger;

char text[ScriptSize];

void perform(Script script)
{
    delay(1000);
    script.start();
    while (script.run()) {
        if (readButtonEvent() == 'C') script.cancel(); // C stops
    }
    if (script.failed()) {
        setLed(4, true);
        Serial.print(script.mistake() ? F("Mistake at character ") : F("Blocked at character "));
        Serial.println(script.position() + 1);
    }
}

void setup()
{
    begin();
    Serial.begin(9600);
    loadScript(text);
}

void loop()
{
    static uint8_t length;
    while (Serial.available()) {
        const char c = Serial.read();
        if (c == '\n' || c == '\r') {
            if (length) Serial.println(saveScript(text) ? F("Stored. Press C.") : F("Not stored."));
            length = 0;
        } else if (length < ScriptSize - 1) {
            text[length++] = c;
            text[length] = 0;
        }
    }

    const char event = readButtonEvent(); // the letter is small when a button is released
    if (event == 'a') perform(Script(F("N1 4(F200 L90) N0")));
    if (event == 'b') perform(Script(F("V60 U800 N15 W500 N0 L180 F300")));
    if (event == 'c') perform(Script(text));
}
