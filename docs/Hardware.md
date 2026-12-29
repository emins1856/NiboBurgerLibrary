# Hardware and resource use

## Robot

| Part | Configuration |
| --- | --- |
| Controller | ATmega16A, 15 MHz, 16 KB flash, 1 KB SRAM, 512 bytes EEPROM |
| LEDs 1 to 4 | PB1 to PB4 |
| Motors | PWM on PD4 (left) and PD5 (right), direction on PD6 and PD7, 14.7 kHz |
| Encoders | PD2 (left), PD3 (right), one signal per wheel |
| Buttons | Three buttons share analog input PA4 |
| Sensor slots | Front: FL, FR, FLL, FRR. Floor or rear: BL, BC, BR |
| Extension ports | X11: LED signals and KEY. X12: I2C. X13: serial |
| Programmer | Built-in USBasp |

With the standard 125:1 gearing one wheel turn is 100 encoder ticks. Wheels have a diameter of 45 mm. The 25:1 gearing reverses the driving direction and is not supported by the movement functions.

## Used by the library

| Resource | Used for | Consequence |
| --- | --- | --- |
| Timer0 | Arduino time, and the drive controller through its compare interrupt | `millis()` and `delay()` work normally |
| Timer1 | Motor PWM | Not available for Servo and similar libraries once the drive is started |
| Timer2 | Not used | Free, for example for `tone()` or the TimerInterrupt example |
| EEPROM | Calibrations, results, settings and a script, at the upper end: up to about 240 bytes, and 252 more with a recording | Use low addresses for your own data |
| ADC | Continuous sensor scan, about 8 ms per round, or 3 to 4 ms with `focusSensors` | Use the library functions instead of `analogRead()` |
| INT0, INT1 | Encoders | `attachInterrupt()` is only available for INT2 on PB2, which is shared with LED 2 |

Parts that a sketch does not use are not linked. Blink needs 658 bytes of flash, the LineFollower example about 7.2 KB. With every driver, the position estimate and the serial port active, about half of the SRAM remains free.

## Sensor positions

The floor slots lie side by side near the front edge. The inner front slots look straight ahead, the outer ones diagonally outward. The manual gives no exact measures, so the library learns what it needs: `calibrateCrossing` measures the floor sensors, `wallLevel` the wall distance and `calibrateObstacles` the readings without an obstacle. The manual tests the infrared bricks with a finger at about 3 cm, so expect a short range that depends on the surface.

## Drive controller

The encoders give about one tick every 10 ms at full speed, which is too coarse to measure speed directly. The controller therefore moves a *reference position* along at the commanded speed, 100 times per second, and compares it with the ticks counted so far:

```
PWM = friction + feedForward * speed + kp * error + ki * sum(error)
```

- Friction and feed-forward are the same for both motors until `calibrateMotors` measures them.
- Because the error is a distance, the average speed is exact and both wheels stay in step, which keeps the robot straight.
- Distances use a trapezoidal profile: accelerate, cruise, brake.
- On arcs, both wheels share one profile in proportion to their paths.
- If a wheel falls 16 ticks behind, both references wait for it. The robot then drives slower but keeps its course.
- The encoders have no direction signal. The motors therefore never push against the direction of travel, and a reversal waits until the wheels stand still.
- Each movement corrects the last few ticks that the previous one missed or overshot.

All calculations use integers. Other interrupts stay enabled during the calculation. In simulation the controller needs about 1.5 % of the processor time and the sensor scan about 8 %.
