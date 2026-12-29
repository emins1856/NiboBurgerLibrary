# API reference

```cpp
#include <NiboBurgerLib.h>
using namespace NiboBurger;
```

Lengths are millimetres, speeds are millimetres per second and angles are degrees. Positive angles turn **left**.

## Start

| Function | Description |
| --- | --- |
| `begin()` | Starts LEDs, buttons, sensors and drive. Motors stay off. |
| `beginLeds()`, `beginAnalog()`, `beginSurface()`, `beginDrive()` | Start single parts to save memory. `beginAnalog()` covers buttons, battery and infrared sensors. `beginSurface()` adds the floor sensors. |

## Movements

| Function | Description |
| --- | --- |
| `bool driveDistance(mm, speed = 70)` | Drives straight and returns when finished. Negative values drive backward. |
| `bool turn(degrees, speed = 50)` | Turns on the spot. |
| `bool driveArc(radius, degrees, speed = 70)` | Drives a curve, left for positive and right for negative degrees. A negative radius drives backward. |
| `startDistance`, `startTurn`, `startArc` | Same parameters, but return immediately. |
| `bool isMoving()` | True while a started movement is in progress. |
| `bool waitForMove()` | Waits for it. |
| `bool driveUntil(condition, maximum = 1000, speed = 70)` | Drives until a function returns true, then stops: `driveUntil(obstacleAhead)`, `driveUntil(lineVisible)` or your own `bool` function. Returns false if that does not happen within `maximum` mm or a wheel is blocked. |

The functions that wait return `true` when the target was reached, and `false` when a wheel was blocked or the movement took far too long (twice the travel time plus five seconds). In both cases the motors are off. A new command replaces a running one. If the robot is still rolling the other way, it stops first.

`speed` is the speed of the faster wheel. In an arc that is the outer one.

## Speed and power

| Function | Description |
| --- | --- |
| `setSpeed(left, right)`, `setSpeed(both)` | Holds a speed until the next command. The robot ramps up, down and through direction changes. The motors reach about 140 mm/s. |
| `stop()` | Slows down smoothly. |
| `stopMotors()` | Stops at once. |
| `setMotorPwm(left, right)` | Raw motor power from -1022 to 1022 without speed control. It stays on until you change it. |
| `DriveState driveState()` | `DriveIdle`, `DriveSpeed`, `DriveMoving`, `DriveDone`, `DriveStalled` or `DriveTimeout`. |
| `setDriveTimeout(ms)` | Safety for sketches that send speeds all the time: motors off if `setSpeed`, `followLine` or `setMotorPwm` is not called again in time. 0 switches it off (default). |

If a wheel is blocked during `setSpeed`, the motors switch off after about a second and the state becomes `DriveStalled`. Repeating the same speed then has no effect. Call `stop()` or give another command to continue.

## Adjusting the drive

| Function | Description |
| --- | --- |
| `setDriveCalibration(ticksPerMeter, ticksPerTurn)` | Encoder ticks for one metre, and for a full turn on the spot (both wheels added). Defaults: 705 and 500. |
| `calibrateDistance(mm)` | Measures ticks per metre while driving across two parallel black lines, `mm` apart (100 to 2000). Needs calibrated floor sensors. |
| `calibrateTurn()` | Measures ticks per turn while turning above a straight black line. |
| `saveDriveCalibration()`, `loadDriveCalibration()` | Store and load both values. `begin()` loads them. |
| `driveCalibration(ticksPerMeter, ticksPerTurn)` | Reads the current values into two variables. |
| `setAcceleration(mmPerSecond2)` | Speed ramp, about 280 by default. |
| `setDriveGains(kp, ki, feedForward)` | Controller strength, 24, 40 and 8 by default. See the ControllerTuning example. |

### Motor calibration

Motors differ a little. By default, the controller treats both the same and corrects the difference while driving. After a calibration it knows what each motor needs.

| Function | Description |
| --- | --- |
| `bool calibrateMotors()` | Drives about 50 cm forward and back at two speeds and measures the power. Returns false if a wheel is blocked, too weak for the test speed (about 78 mm/s) or a value is implausible. |
| `saveMotors()`, `loadMotors()` | Store and load the result. Call `loadMotors()` after `begin()`. |
| `MotorReport motorReport()` | `topSpeedLeft`, `topSpeedRight` in mm/s, `frictionLeft`, `frictionRight` as PWM, `imbalance` in percent (positive if the left motor is faster). Only meaningful after a calibration. The top speeds are calculated, not driven. |

`setDriveGains` replaces the feed-forward of both motors.

## Odometry and position

| Function | Description |
| --- | --- |
| `readTicks(left, right, reset = false)` | Reads both encoder counters together. One tick is about 1.4 mm. |
| `resetPose()` | Makes the current place the origin and starts tracking in the background. |
| `setPose(x, y, heading)` | Corrects the estimate at a known place, for example at a crossing. |
| `Pose updatePose()` | Returns `x` (forward), `y` (left) and `heading` (-180 to 180). The range is about 32 m in each direction. |

The encoders cannot sense direction. Ticks count in the direction the motor was last driven, so pushing the robot by hand can count the wrong way.

## Navigation

Points use the coordinates of the position estimate. Call `resetPose()` at the start.

| Function | Description |
| --- | --- |
| `bool driveTo(x, y, speed = 70)` | Turns towards a point and drives there, with small corrections at the end. The final heading can be any. |
| `bool turnTo(heading, speed = 50)` | Turns to an absolute heading the shorter way. |
| `bool drivePath(points, speed = 70)` | Drives through an array of `Waypoint {x, y}` without stopping. Corners are cut by up to 40 mm, the last point is reached accurately. |
| `bool steerTo(x, y, speed = 70)` | One steering step, call it continuously. The point may move. Returns false after arrival or if blocked. |
| `bool navigateTo(x, y, speed = 70)` | Like `driveTo`, but backs off from obstacles and passes them. Gives up after eight attempts without progress. It cannot leave a dead end that is larger than the robot can see. |
| `headingTo(x, y)`, `distanceTo(x, y)` | Direction in degrees and distance in mm. |

Wheel slip adds up. Expect growing errors on long drives, and call `resetPose()` at a known place.

## Movement lists

```cpp
const Move dance[] = {Move::distance(200), Move::turn(90), Move::arc(100, 180), Move::wait(500)};
MoveSequence show(dance);
```

Call `show.start()` once and `show.run()` continuously. `run()` returns false at the end. `cancel()` stops, `failed()` reports a blocked movement and `step()` the current entry. An entry needs 5 bytes of SRAM.

## Obstacles

| Function | Description |
| --- | --- |
| `irLeft()`, `irRight()` | Reflected infrared light. The stronger of the inner and outer front slot counts. Ambient light is subtracted. |
| `obstacles(threshold = 15)` | `ObstacleLeft`, `ObstacleRight`, both combined, or 0. |
| `obstacleAhead()` | True if one of the two slots that look straight ahead sees something. |
| `irLevel(ANALOG_FLL)` | One slot: `ANALOG_FLL`, `ANALOG_FL`, `ANALOG_FR` or `ANALOG_FRR`. |
| `bool calibrateObstacles()` | Call it with nothing in front of the robot. Later readings are relative to this state. Returns false if something is close. Lost after a reset. |
| `lightLeft()`, `lightRight()` | Infrared light from outside, seen by the outer slots. |

The reading depends on the surface as well as the distance, so it is not a distance in millimetres.

## Faster sensor readings

| Function | Description |
| --- | --- |
| `focusSensors(FloorSensors)` | Reads only the three floor sensors, about 360 instead of 124 times per second (simulated). |
| `focusSensors(FrontSensors)` | Reads only the four front sensors, about 280 times per second. |
| `focusSensors(AllSensors)` | Back to normal. |

The other sensors read 0 meanwhile, so **obstacles are not seen** with `FloorSensors`. Buttons and battery are still read, but only in every fourth round. Use it for precise timing and fast recordings. `LineRacer` did not get faster with it in simulation.

## Walls

`followWall` uses the outer slots, which look diagonally forward. Put the robot parallel to the wall and let it learn the reading at the wanted distance:

```cpp
const uint16_t level = wallLevel(ObstacleLeft); // wall on the left
while (followWall(ObstacleLeft, level)) {
}
```

`bool followWall(side, level, speed = 70)` is one steering step. It turns away in inner corners and curves around outer corners. It stops and returns false if it finds no wall for 6 seconds or a wheel is blocked.

`alignToWall()` puts the robot square in front of a wall, always at the same distance. This removes the errors that build up in heading and position while driving. The robot has to learn the readings first: put the robot straight in front of a wall, 30 to 50 mm away from it, and call `learnWallAhead()` once after the start. Both functions use the two slots that look straight ahead and return false without a wall. `alignToWall()` also returns false if a wheel is blocked. The Micromouse example learns by itself.

## Lines and colours

Calibrate once with the FloorCalibration example.

| Function | Description |
| --- | --- |
| `calibrateBlack()`, then `calibrateWhite()` | Learn the surface under all three floor sensors. `calibrateWhite()` returns false if both look almost the same. |
| `saveCalibration()` | Stores a usable calibration permanently. |
| `lineVisible()` | True if a sensor sees a dark line. |
| `linePosition()` | -1000 (left) to 1000 (right). |
| `bool followLine(speed = 70, gainPercent = 120)` | One steering step, call it continuously. Turns on the spot at corners of up to about 120 degrees and crosses gaps of up to 50 mm. Returns false where the line ends, when all sensors stay dark for 1.5 s, or when a wheel is blocked. |
| `Color detectColor()` | `ColorBlack`, `ColorWhite`, `ColorRed`, `ColorGreen`, `ColorBlue`, `ColorYellow` or `ColorUnknown`. |
| `colorName(color)` | Text for `Serial.print`. |
| `readSurface(SURFACE_L)` | Calibrated brightness, 0 to about 1023. Also `SURFACE_C` and `SURFACE_R`. |
| `surfaceRgb()`, `surfaceHsv()` | Packed colour, 8 bits per component. |

## Tape grids

A crossing is a place where all three floor sensors are dark. A branch to one side only cannot be told apart from a line beside the middle, so let all tapes extend about 50 mm beyond the outer crossings.

| Function | Description |
| --- | --- |
| `bool calibrateCrossing()` | Measures the distance from the sensors to the axle. Place the robot 30 to 150 mm in front of a single line, pointing at it. |
| `saveCrossingOffset()`, `setCrossingOffset(mm)`, `crossingOffset()` | Store, set or read this distance. A stored value is loaded when needed. |
| `bool followToCrossing(speed = 70, condition)` | Follows the line to the next crossing and stops with the axle on it. With a condition such as `obstacleAhead` it also stops there and returns false. |
| `bool turnToLine(degrees)` | Turns by about this angle and stops on the line there. |
| `lineCrossing()` | True while all three sensors are dark. |

## Aligning with a line

`bool alignToLine(maximum = 300)` drives to a dark line ahead, at most `maximum` mm, and turns until the robot stands at a right angle to it. Each turn makes the heading a little less accurate, and a line on the floor corrects it. Then use `setPose()` to correct the position estimate, too. False if there is no line or a wheel is blocked. It needs calibrated floor sensors and should face the line within about 30 degrees.

## Mazes

`#include <NiboMaze.h>` adds the map `Maze<Width, Height>`, up to 200 cells with two bytes each and at most 127 in one direction. It only calculates, so it works with walls (Micromouse example) and with tape grids (GridCourier example). Directions count quarter turns to the left: 0 is +x, 1 is +y, 2 is -x, 3 is -y.

| Function | Description |
| --- | --- |
| `setWall(x, y, direction, present = true)`, `wall(x, y, direction)` | Change or read a wall. Unknown walls count as open. |
| `visit(x, y)`, `visited(x, y)` | Remember explored cells. |
| `block(x, y)` | Close a cell on all sides, for an obstacle in an open room. See the FloorCleaner example. |
| `flood(x, y)`, `floodUnvisited()` | Calculate the distances to a cell, or to the nearest unexplored one. |
| `next(x, y, facing)` | Best direction from a cell, `NoWay` at the target or without a path. |
| `straight(x, y, direction)` | Cells to go without a turn. |
| `distance(x, y)`, `stepX(direction)`, `stepY(direction)`, `clear()` | Helpers. |

## Scripts

`#include <NiboScript.h>`

```cpp
Script dance(F("4(F200 L90)"));
dance.start();
while (dance.run()) { }
```

| Function | Description |
| --- | --- |
| `Script(F("..."))`, `Script(text)` | A program as text, in flash or in an array. See [Scripts](Scripts.md) for the commands. |
| `start()`, `bool run()`, `cancel()` | Call `run()` continuously. It never waits and returns false at the end. |
| `failed()`, `mistake()`, `position()` | `failed()` is true after a blocked movement or a mistake in the text, `mistake()` only after a mistake. `position()` is the character where the script stopped, counted from 0. |
| `saveScript(text)`, `loadScript(array)` | Keep one script with up to 47 characters in EEPROM. The array has the size `ScriptSize`. |

## Behaviours and states

`#include <NiboBehavior.h>`

| Function | Description |
| --- | --- |
| `runBehaviors(list)` | Calls functions in order of their priority until one returns true. That one controls the robot. See the StayInside example. |
| `StateMachine robot(Search);` | `robot.go(Push)` changes the state, `robot.entered()` is true once after each change, `robot.time()` returns how long the state has been active, in ms. See the Patrol example. |

## Settings without a PC

`#include <NiboSettings.h>`

```cpp
Setting list[] = {{30, 10, 4}, {40, 20, 4}}; // lowest value, size of a step, first step (0 to 15)
Settings settings(list, 1);                  // 1: number of the sketch
```

| Function | Description |
| --- | --- |
| `settings.edit()` | Change the values with the buttons: B less, C more, A next. The LEDs show the step as a binary number. Stores the values at the end. |
| `settings.load()`, `settings.save()` | EEPROM. Only a sketch with the same number loads them. |
| `list[0].value()` | The current value. |

## Messages between two robots

`#include <NiboLink.h>`. **Experimental**: it works between two simulated robots. The range of the real infrared bricks is unknown.

| Function | Description |
| --- | --- |
| `sendMessage(number)` | Sends 0 to 255 with the two inner front bricks, 37 ms. |
| `bool receiveMessage(number, ms = 200)` | Listens. True if a complete message with a correct checksum arrived. |

## Racing and timing

`#include <NiboRace.h>`. The start line is a strip of tape across the way that covers all three floor sensors.

| Function | Description |
| --- | --- |
| `startCountdown()` | All LEDs on, then one goes out per second. |
| `LineRacer racer(SportProfile);` | Follows a line faster than `followLine`. Profiles: `CarefulProfile`, `SportProfile`, `FastProfile`. |
| `racer.start()`, `racer.run()` | Start, then call `run()` continuously. It returns false and stops the motors when the line is lost, the robot is lifted or the wheels stop turning. |
| `racer.lapCompleted()`, `racer.timer` | True once per lap, and the lap timer. |
| `LapTimer timer(300);` | Times any movement from strip to strip. Strips within 300 mm after the last one are ignored. |
| `timer.start()`, `timer.update()` | Reset, then call `update()` continuously. True after each lap. |
| `laps()`, `last()`, `best()`, `current()` | Number of laps and times in ms. The sensors are read about every 8 ms, which limits the resolution. |
| `lapDistance()`, `lapTurn()` | Distance in mm and turning in degrees of the last lap, both measured by the wheels. |

Your own profile: `RaceProfile mine = {90, 120, 50};` means 90 % power, 120 % steering and 50 % damping. `racer.setProfile(mine)` changes it at any time.

`LineRacer` drives the outer wheel with constant power, so its speed depends on motors and battery. `followLine` holds the speed you ask for. Both manage sharp corners and gaps in the line, but a corner costs the racer time, and it may miss corners sharper than 120 degrees. The line should be 15 to 25 mm wide. Thinner lines work only partly.

A closed track without crossing itself turns the robot by 360 degrees. The difference between `lapTurn()` and 360 or -360 is the error of the odometry. It combines calibration, slip and encoder errors. **The robot cannot measure wheel slip directly**: the encoders only see the wheels, not the floor.

## Results

| Function | Description |
| --- | --- |
| `setRobotNumber(number)` | Stored number of the robot, 0 to 254. |
| `bool saveResult(course, ms, detail = 0)` | Stores a time up to 655 s and a value of your choice. The robot keeps the newest 14 results. |
| `resultCount()`, `readResult(index, result)` | Read them, 0 is the newest. |
| `bestResult(course)` | Best stored time in ms, 0 without a result. |
| `clearResults()` | Forget all results. Run numbers go on. |

Courses: `CourseSprint`, `CourseLine`, `CourseGrid`, `CourseMaze`, or 100 to 254 for your own. See [Competition](Competition.md).

## Recording

`#include <NiboRecorder.h>`. A `Recorder` needs 246 bytes of SRAM and 252 bytes of EEPROM.

| Function | Description |
| --- | --- |
| `start(channels, interval)` | Begin a recording with this many values per row and an interval in ms. |
| `due()` | True when it is time for the next row. Then call `add(value)` once per channel. |
| `full()` | True when 120 values are stored, for example 60 rows with two channels. |
| `save()`, `load()` | Store and load. Saving takes about 2 s, so stop the robot first. The previous recording is replaced. |
| `value(index)`, `set(index, value)`, `count()`, `late()` | Read or change values. `late()` counts rows that came more than half an interval too late. |

Copy the recording with `python nibo_results.py recording --out data.csv`, or draw it with `chart --out data.svg --names distance,power`. If the first two values are x and y, `chart --path --out path.svg` draws the path of the robot. See [PC tool](PCTool.md).

## Diagnostics

`#include <NiboDiagnostics.h>`

| Function | Description |
| --- | --- |
| `unusedMemory()` | Bytes of SRAM never used since the reset, without `malloc()` and `String`. Keep at least 100. |
| `driveStatus()` | `lagLeft`, `lagRight`: mm behind the commanded position. `powerLeft`, `powerRight`: percent of full power. |
| `LoopMonitor monitor;` | `monitor.mark()` once per `loop()`, then `longest()` and `average()` in microseconds. |
| `Statistics values;` | `add(value)`, then `count()`, `mean()`, `deviation()`, `smallest()`, `largest()`. |
| `showDigits(value)` | Shows a number digit by digit on the LEDs, each digit as a binary number. |

## LEDs, buttons, battery

| Function | Description |
| --- | --- |
| `setLed(1 to 4, on)`, `toggleLed(led)`, `setLeds(a, b, c, d)` | Switch LEDs. |
| `showNumber(0 to 15)`, `showLevel(value, full)` | Show a binary number or a bar. |
| `buttons()` | Held buttons: `ButtonA`, `ButtonB`, `ButtonC`. `ButtonsUnstable` while the reading settles. |
| `readButtonEvent()` | Next event: `'A'` pressed, `'a'` released, 0 for none. Up to eight events are kept. |
| `readButtonPress(longMs = 700)` | `'a'` after a short press, `'A'` once a button is held for this time, 0 for none. Do not mix it with `readButtonEvent()`. |
| `waitForButton()` | Waits for a press and release. |
| `batteryMillivolts()`, `batteryBelow(mV)` | Estimated supply voltage in 20 mV steps. |

## Helpers

| Class | Use |
| --- | --- |
| `Smoother<3> filter;` | `filter.add(irLeft())` averages noisy readings from 0 to 1023. |
| `Median filter;` | `filter.add(irLeft())` removes single wrong values. |
| `Hysteresis near(15, 30);` | `near.update(irLeft())` is true above 30 and false below 15, without flickering in between. |
| `Every blink(500);` | `if (blink.due())` runs a task twice per second without `delay()`. |

## Advanced

- `readAnalog(channel, mode)` returns single sensor values, for example `readAnalog(ANALOG_FL, ANALOG_ACTIVE)`. Modes are `ANALOG_PASSIVE` (LED off), `ANALOG_ACTIVE` (LED on) and `ANALOG_DIFFERENTIAL`.
- `niboburger/motion.h` is the drive controller in encoder ticks, for use from C.
- The headers of the original C library are available as `niboburger/*.h`.
