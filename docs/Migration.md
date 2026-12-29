# Migration

How to move from the original library or from an earlier version of NiboBurgerLib.

## Sketches with `NIBOburger.h`

They compile without changes. This was checked with all twelve NIBO Burger tutorial sketches of NiboRoboLib 3.6. Some details behave differently:

| Topic | Now |
| --- | --- |
| `Engine.setSpeed()` | Nominal speeds are the same as before. The original documentation says ticks per second, but one unit was in fact about two encoder ticks per second. The new functions use real units. |
| `Engine.setTargetRel()`, `setTargetAbs()` | The motors switch off at the target. Previously the regulator stayed active. `getTargetDist()` is 0 when finished. |
| Reversing | The motors wait until the wheels stand still, so a reversal takes slightly longer. `setPWM` still reverses at once. |
| Blocked wheels | Motors switch off after about a second. Repeating the same `Engine.setSpeed()` has no effect until `Engine.stop()` or another speed is sent. |
| `getKeyChar()` | Returns events in the order they happened. Previously the newest came first. |
| HSV colours | Hues are now correct, see below. |
| `Sensor.activate()` | Has no effect, as before. |

### HSV colours

The original hue calculation overflowed for some colours, and its reference colours were recorded with that error. Red, for example, had a violet hue that changed with brightness. The calculation and the constants `ColorHSV::CALIBRATE_RED`, `CALIBRATE_GREEN` and `CALIBRATE_BLUE` are corrected together. If your sketch contains its own HSV numbers measured with the original library, measure them again.

## New sketches

| Original | NiboBurgerLib |
| --- | --- |
| `NIBOburger.begin()` | `begin()` |
| `Engine.setPWM(l, r)` | `setMotorPwm(l, r)` |
| `Engine.setSpeed(25, 25)` | `setSpeed(70)` in mm/s |
| `Engine.setTargetRel(...)` and waiting | `driveDistance(200)`, `turn(90)` |
| `SensorFL.get()`, `SensorFLL.get()` | `irLeft()` |
| `SurfaceSensor.getColorHSV()` and comparing | `detectColor()` |
| `NIBOburger.getKeyChar()` | `readButtonEvent()`, `waitForButton()` |

Both styles can be used in one sketch.

## From an earlier version

Find your current version below and read that section and every section above it. Boards Manager still offers every version since 0.5.0.

### 0.11.1 or 0.11.2

Nothing to change.

### 0.11.0

- `driveUntil` now also stops the robot if the condition is already true at the start. Before, a robot that was rolling kept its speed.
- After `alignToWall` fails because of a blocked wheel, `driveState()` is `DriveStalled`. Call `stop()` before you repeat an earlier `setSpeed`.

### 0.10.0 or 0.9

`followLine` now turns on the spot to find the line behind a sharp corner. Before, it stopped there. At the end of a line it stops after about 60 mm instead of searching for 1.5 s. Change your sketch if it handles sharp corners itself after `followLine` has returned false.

### 0.8.0

Repeat `calibrateMotors` if one of your motors is weak or the battery was low, because 0.8.0 could store a wrong value.

### 0.7.0

New names in the namespace are `MotorReport` and the motor functions. Everything about racing and diagnostics is in headers of its own.

### 0.6.0

The library defines new names in the namespace `NiboBurger`, such as `Move`, `Median` and `Every`. If your sketch uses one of them itself, rename it there.

### 0.5.0

After a blocked wheel, call `stop()` before repeating the same `setSpeed`. Calling `updatePose()` regularly is no longer necessary.

### 0.4.0 preview

Install the board through Boards Manager. If you copied `hardware/nibo` or `libraries/NiboBurgerLib` into your sketchbook, remove those folders first, because they take priority. `NiboRoboLibBurger.h` remains available.
