// How many clock cycles do common operations take?
//
// One cycle lasts 1/15 microsecond. Timer1 counts every cycle, because this
// sketch does not use the motors. The empty measurement is subtracted.
//
// All results go to the serial port on extension port X13 (9600 baud).
// Without a serial adapter: button A selects the next line of the list, LEDs
// show its number, then the cycles digit by digit, each as a binary number.
#include <NiboDiagnostics.h>
using namespace NiboBurger;

// volatile forces the compiler to do the calculation while the sketch runs.
volatile uint8_t byteA = 200, byteB = 7;
volatile int16_t intA = 12345, intB = 67;
volatile int32_t longA = 1234567, longB = 89;
volatile float floatA = 123.4, floatB = 5.6;

struct Test {
    const char *name;
    void (*run)();
};

const Test tests[] = {
    {"empty", [] {}},
    {"PORTB |= bit", [] { PORTB |= _BV(PB4); }},
    {"setLed", [] { setLed(4, true); }},
    {"digitalWrite", [] { digitalWrite(IO_LED4, HIGH); }},
    {"8 bit multiply", [] { byteA = byteA * byteB; }},
    {"16 bit multiply", [] { intA = intA * intB; }},
    {"16 bit divide", [] { intA = intA / intB; }},
    {"32 bit multiply", [] { longA = longA * longB; }},
    {"32 bit divide", [] { longA = longA / longB; }},
    {"float multiply", [] { floatA = floatA * floatB; }},
    {"float divide", [] { floatA = floatA / floatB; }},
    {"float sine", [] { floatA = sin(floatB); }},
};
const uint8_t Count = sizeof tests / sizeof tests[0];

uint16_t cycles(const Test &test)
{
    noInterrupts(); // nothing may run in between
    TCNT1 = 0;
    test.run();
    const uint16_t result = TCNT1;
    interrupts();
    return result;
}

void setup()
{
    beginLeds();
    beginAnalog(); // buttons
    TCCR1A = 0;         // count from 0 to 65535, no outputs
    TCCR1B = _BV(CS10); // one step per clock cycle
    Serial.begin(9600);
    for (const Test &test : tests) {
        Serial.print(test.name);
        Serial.print(F(": "));
        Serial.println(cycles(test) - cycles(tests[0]));
    }
}

void loop()
{
    static uint8_t selected = 0;
    if (readButtonEvent() != 'a') return;
    selected = selected % (Count - 1) + 1;
    showNumber(selected);
    delay(2000);
    showDigits(cycles(tests[selected]) - cycles(tests[0]));
}
