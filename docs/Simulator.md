# Simulator

The simulator is a web page that runs the same machine code as the robot. It works offline, needs no installation and does not send your sketch anywhere. It was tested in Chrome. Other current browsers should also work.

1. Download [NiboBurgerSimulator.html](https://github.com/emins1856/NiboBurgerLibrary/releases/latest/download/NiboBurgerSimulator.html) and open it in your browser.
2. Choose an example and press the buttons A, B and C below the LEDs, or the keys 1, 2 and 3.

## Your own sketch

1. In the Arduino IDE choose **Sketch > Export Compiled Binary**.
2. Drop the file ending in `.ino.hex` onto the page. It is in the folder `build` of your sketch.

## What you can do

- Drive on eleven floors: race track, winding line, tape grid, maze, room with boxes, colour fields and more. Draw lines and boxes with the mouse, or load a picture as the floor.
- Watch LEDs, wheel speeds, sensors and the path. Use the serial port, which the USB cable of the robot does not offer.
- Block a wheel, lift the robot or lower the battery voltage and see whether your sketch reacts safely.
- Add a second robot with the same program.
- Save the EEPROM and evaluate it like that of a real robot: `python nibo_results.py report --dump eeprom.bin`.
- See when a program runs out of memory. On a real robot you would only notice strange behaviour.

## Accuracy

| Part | Model |
| --- | --- |
| Program | All instructions of the ATmega16A except self-programming, with their clock cycles. Results and cycle counts agree with the simavr simulator for all arithmetic instructions, floating point and 32-bit calculations. |
| Timers, interrupts, analog converter, serial port, EEPROM | As far as the library and usual sketches need them. SPI, I2C and the watchdog are missing. |
| Motors | Friction, full speed and a time constant. **Assumed values.** |
| Sensors | **Assumed** positions, brightness and range. |
| Floor | Flat and even. Slip can be switched on as a random loss. |

A sketch that works here can still fail on the robot, so test it there with the wheels lifted first. You can bring the model closer to your robot: run the RobotTest example on it and enter friction, full speed and time constant from the report under **Robot model**.

## Checking many sketches

[`simulator/run.cjs`](https://github.com/emins1856/NiboBurgerLibrary/tree/main/simulator) in the repository runs a sketch without a browser and compares the result with what you expect. It needs [Node.js](https://nodejs.org). This starts a sketch, presses A after half a second and checks that the robot has turned once and stands within 20 mm of its start at (200, 200):

```
node simulator/run.cjs DriveSquare.ino.hex --press A@500 --time 25000 --expect "heading>350" --expect "x<220" --expect "y>180"
```

`--csv FILE` writes the movement as a table, `--set noise=5` changes the robot, `--world "Race track"` the floor. The beginning of the file explains all options. The exit code is 1 if something is not as expected, so a script can check a whole class.

`simulator/profile.cjs` shows which functions need the processor time.

## Building the page

The page is made from the files in `simulator/src`:

```
node simulator/build.mjs NiboBurgerSimulator.html FOLDER_WITH_HEX_FILES
```

Without the last argument it contains no examples. `avr.js` and `robot.js` also run in Node.js, for example to test sketches automatically:

```js
require('./simulator/src/avr.js');
require('./simulator/src/robot.js');
const { Robot, WORLDS, parseHex } = globalThis.Nibo;
const robot = new Robot(WORLDS['Race track']());
robot.load(parseHex(require('fs').readFileSync('LineRace.ino.hex', 'utf8')));
robot.run(500);  // ms
robot.keys = 4;  // hold button C
robot.run(200);
robot.keys = 0;
robot.run(20000);
console.log(robot.x, robot.y, robot.leds());
```
