# Changelog

Versions before 1.0.0 were pre-releases.

## 1.0.0

The first stable release. Library and board behave exactly as in 0.11.2, and sketches need no changes.

### Changed

- Shorter README with direct download links and first steps.
- New documents: [Examples](docs/Examples.md) and [PC tool](docs/PCTool.md).
- Clearer installation guide, migration notes and code comments.
- The separate source archive is gone. GitHub offers the source code with every release.

## 0.11.2

### Fixed

- `followWall` and `followLine` can now take over from a rolling robot. Before, they could stop at once if they had last been used some seconds earlier: `followWall` when the wall was not visible yet, `followLine` when it started on a dark crossing. A pause of more than a second between two calls now counts as a new start.

## 0.11.1

A review of the whole library. It corrects cases where a function left something behind that disturbed the next call.

### Fixed

- `followLine` and `LineRacer` remembered the search for a lost line after the robot had been stopped. A new start without a line then drove off instead of returning false.
- `driveUntil` did not stop a rolling robot if its condition was already true.
- `alignToWall` hid a blocked wheel from `driveState()`.
- `Maze` accepted sizes above 127 cells in one direction, which its coordinates cannot hold.
- The Patrol example reported a low battery at 4200 mV. It now uses 3700 mV like the other examples and the original library.
- The Navigator example showed the previous result while it was already running again.
- `keywords.txt` had missing, outdated and damaged entries.

### Changed

- Revised documentation. [Migration](docs/Migration.md) now covers the changes since 0.9.

## 0.11.0

Line following, the maze solver and two examples cope better with difficult conditions.

### Added

- `alignToWall` and `learnWallAhead` line the robot up with a wall and so correct its heading and position.
- `readButtonPress` tells short from long presses.
- `Maze::block` for obstacles in open rooms.
- Examples FloorCleaner (visits the free places of a room) and ButtonPresses.
- Simulator: floors "Corners and gaps" and "Room to clean".
- `simulator/run.cjs` checks sketches from the command line, `simulator/profile.cjs` shows where the processor time goes.

### Improved

- `followLine` and `LineRacer` follow right angles and corners of up to about 120 degrees. Before, they stopped there. `LineRacer` now also crosses gaps of 50 mm.
- `followLine` calculates only when there are new sensor readings, so it returns about 30 times faster on average (simulated).
- The maze solver is two to three times as fast (8 x 8 cells: 2.4 to 4.3 ms, simulated).
- The Micromouse example corrects its position at walls and tolerates larger calibration errors.

### Changed

- `followLine` stops about 60 mm behind the end of a line instead of searching for 1.5 s. After a corner that it cannot find, it searches on both sides first.

### Known limits

- Lines should be 15 to 25 mm wide. On 12 mm lines, the robot sometimes fails, also in a few cases where 0.10.0 did not.
- `LineRacer` can miss corners sharper than 120 degrees, and right angles with weak motors.
- FloorCleaner leaves out squares that a box partly covers, or where the robot touched something.

## 0.10.0

A simulator for sketches, and new ways to program the robot.

### Added

- `NiboBurgerSimulator.html`: a web page that runs compiled sketches on a simulated robot, offline and without installation. See `docs/Simulator.md`.
- `NiboScript.h`: move the robot with short texts such as `4(F200 L90)`, also over the serial port. See `docs/Scripts.md`.
- `alignToLine` turns the robot to a right angle with a line and so corrects its heading.
- `NiboBehavior.h`: `runBehaviors` for behaviours with priorities, `StateMachine` for programs with states.
- `NiboSettings.h`: change numbers of a sketch with buttons and LEDs, without a PC.
- `NiboLink.h`: two robots exchange numbers over infrared light. Experimental.
- `focusSensors` reads only the floor or only the front sensors, up to three times as often.
- `nibo_results.py chart` draws a recording or the path of the robot as an SVG picture.
- Examples ScriptRobot, LineAlign, PathRecorder, StayInside, Patrol, TunedFollower and RobotTalk.

### Fixed

- `analog_setExtToggleMode` switched the light of a different sensor than requested, except for `ANALOG_BL`. This error comes from the original library.
- The OriginalInterface example started to drive right after the upload. It now waits for a button.

## 0.9.1

### Fixed

- `nibo_results.py` could not read the robot if AVRDUDE 7 or 8 was installed, for example by a newer Arduino AVR package. The library itself has not changed.

## 0.9.0

The robot measures itself and hands the data to a PC.

### Added

- `NiboRecorder.h`: `Recorder` keeps up to 120 values while the robot drives and stores them. `nibo_results.py recording` turns them into a CSV table.
- Example RobotTest: the robot measures motors, sensors, start, braking and movements in two guided parts. `nibo_results.py report` writes a report with tables.
- Example DataRecorder: records a line following run.
- `nibo_results.py --keep FILE` saves the memory image that was read, `--out FILE` writes to a file.

### Fixed

- `calibrateMotors` accepted wrong values when a motor was too weak to reach the test speed. It now returns false.
- `calibrateMotors` always failed when `setDriveTimeout` was shorter than its measurements.

## 0.8.0

Racing, timing and measuring: robots can compete on standard courses and compare results with earlier ones.

### Added

- `NiboRace.h`: `LineRacer` follows a line with direct motor power and three profiles, `LapTimer` measures laps, `startCountdown` gives the start signal.
- The robot stores its last 14 results. `tools/nibo_results.py` copies them to a PC over the USB cable, keeps a history as CSV file and prints rankings.
- Rules for four standard courses in `docs/Competition.md`.
- `calibrateMotors` measures how much power each motor needs. `motorReport` shows top speeds and the difference between the motors.
- `setPose` corrects the position at a known place.
- `NiboDiagnostics.h`: unused memory, state of the drive controller, duration of `loop()`, mean and standard deviation, numbers on the LEDs.
- Examples MotorCheck, LineRace, Sprint, SlipTest, ShowResults, and three about AVR techniques: LedRegisters, TimerInterrupt, CycleCounter.

### Changed

- The drive controller stores friction and feed-forward for each motor. The defaults have not changed. Sketches that drive need 66 bytes more flash and 6 bytes more SRAM.

## 0.7.0

New functions for navigation, walls, tape grids and mazes, simulated with assumed sensor positions.

### Added

- Navigation in x and y: `driveTo`, `turnTo`, `headingTo`, `distanceTo`, `steerTo` for moving targets, `drivePath` for smooth paths and `navigateTo` for a way around obstacles.
- `MoveSequence` runs a list of movements in the background.
- `driveUntil` drives until a condition is true, for example an obstacle or a line.
- `followWall` keeps the distance to a wall and handles corners.
- Tape grids: `followToCrossing`, `turnToLine`, `lineCrossing`. `calibrateCrossing` lets the robot measure where its floor sensors are.
- `NiboMaze.h`: a map with walls and the flood-fill algorithm of micromouse robots.
- `calibrateObstacles` removes a constant offset of the infrared sensors. `irLevel` reads one slot, `obstacleAhead` only the two in front.
- `lightLeft` and `lightRight` measure infrared light from outside.
- `Median`, `Hysteresis` and `Every` for readings and regular tasks.
- Examples MoveList, ButtonProgram, Waypoints, Navigator, WallFollower, LightFollower, GridCourier and Micromouse.

### Fixed

- Movements of a few millimetres could end as `DriveStalled` with weak motors or batteries, although no wheel was blocked.

### Changed

- Sketches that use the drive need about 100 bytes more flash. The new functions only use memory in sketches that call them.

## 0.6.0

A review of 0.5.0 in simulation found several weaknesses in the drive functions. This version corrects them.

### Fixed

- Distances fell short and the robot veered when the commanded speed was higher than the motors can reach.
- Encoder ticks were counted in the wrong direction when a rolling wheel was reversed. The bridge now changes direction only at standstill.
- Small errors of consecutive movements added up. Four turns of 90 degrees are now one full turn.
- `updatePose` was wrong after `driveDistance`, `turn` and `driveArc`. The position is now tracked in the background.
- `followLine` never stopped when the robot was lifted. It now stops after 1.5 seconds without a bright floor.
- When one wheel was blocked at constant speed, the other kept turning until the stall was detected. Now it waits.
- A sketch that repeats `setSpeed` no longer pushes a blocked wheel again and again. Call `stop()` first.
- Floor calibration with almost no contrast produced random values. It is now rejected.

### Added

- `calibrateDistance` and `calibrateTurn` measure the robot with black tape. `saveDriveCalibration` stores the result, and `begin()` loads it.
- `setDriveTimeout` switches the motors off when a sketch stops sending commands.
- `calibrateWhite` and `saveCalibration` report whether the calibration is usable.
- Examples AutoCalibration and WheelCheck.

### Changed

- Other interrupts continue during the drive calculation, so serial data and encoder signals are not delayed.
- `followLine` slows the inner wheel instead of also speeding up the outer one.
- `driveState()` is `DriveIdle` after `stop()` has finished.
- Driving sketches need about 500 to 1400 bytes more flash than with 0.5.0.

## 0.5.0

### Added

- Movements in millimetres and degrees: `driveDistance`, `turn`, `driveArc`, with background versions, ramps, stall detection and a time limit.
- Speed control in mm/s with `setSpeed`, and adjustable calibration, acceleration and controller gains.
- Position estimate with `updatePose`.
- `obstacles`, `followLine`, `linePosition`, `detectColor`, floor calibration and the `Smoother` filter.
- `begin`, `waitForButton`, `showNumber` and `showLevel`.
- Installation through Boards Manager, including the library.
- The normal **Upload** button writes over the built-in programmer.
- Twenty examples in five groups, and new documentation.

### Changed

- A new drive controller runs 100 times per second and replaces the original speed regulator.
- The board uses link-time optimization, which makes sketches smaller.
- Library and board share one version number.
- Button events are returned in order, and up to eight are kept.
- Motors switch off when a target is reached or a wheel stays blocked.

### Fixed

- Hue values wrapped around for some colours, and in 0.4.0-preview.1 the reference colours did not match the corrected formula, so red was not recognized. Formula and references now agree.

See [Migration](docs/Migration.md) for effects on existing sketches.

## 0.4.0-preview.1

The first public version: board support and library as separate packages, uploading through USBasp in Arduino IDE 2, the `NiboBurgerLib.h` header with LED and button functions, first examples, and the compatibility headers for original sketches.

