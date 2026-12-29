# Examples

Open them in the Arduino IDE under **File > Examples > NiboBurgerLib**. The comment at the top of each sketch explains the buttons and LEDs.

Examples marked with **S** are also included in the [simulator](Simulator.md).

## 1.Basics

| Example | What it does | |
| --- | --- | --- |
| Blink | Blinks an LED | S |
| BlinkWithoutDelay | Blinks two LEDs at different rates | |
| ButtonLeds | Shows the held buttons on the LEDs | S |
| ButtonPresses | Tells short from long presses | S |
| BatteryLevel | Shows the supply voltage as a bar | |

## 2.Driving

Lift the wheels for MotorTest and WheelCheck. The other sketches need free space on the floor.

| Example | What it does | |
| --- | --- | --- |
| MotorTest | First check of motors and encoders | |
| WheelCheck | Turns each wheel exactly ten times to check the encoders | |
| MotorCheck | Measures both motors and stores the result | |
| AutoCalibration | Calibrates distances and angles with black tape | S |
| DriveCalibration | Does the same with a tape measure | |
| RobotTest | Measures the whole robot, for a report on the PC | S |
| DriveSquare | Drives a square | S |
| Slalom | Drives an S-curve with arcs | |
| SpeedControl | Changes the speed with the buttons | S |
| DriveAndBlink | Drives in the background while an LED blinks | |
| MoveList | Runs a list of movements | |
| ButtonProgram | Lets you program a route with the buttons | |
| ScriptRobot | Moves the robot with short texts | S |
| Waypoints | Drives through a list of points | |
| ReturnHome | Drives away and finds the way back | |
| LineAlign | Corrects the heading at a line | S |
| ControllerTuning | Compares soft and stiff controller settings | |

## 3.Sensors

| Example | What it does | |
| --- | --- | --- |
| FloorCalibration | Calibrates the floor sensors, needed for lines and colours | |
| ColorDetector | Recognises the fields of the NIBO colour card | S |
| ObstacleLights | Shows obstacles on the LEDs | |
| SerialMonitor | Sends all sensor readings over the serial port | |
| DataRecorder | Records a line-following run for the PC | |
| PathRecorder | Records the path of the robot for the PC | S |

## 4.Projects

| Example | What it does | |
| --- | --- | --- |
| LineFollower | Follows a dark line | S |
| TunedFollower | Follows a line, with settings that you change on the robot | S |
| WallFollower | Follows a wall around corners | S |
| LightFollower | Drives towards infrared light | |
| ObstacleAvoider | Drives around and avoids obstacles | S |
| Navigator | Drives to a point around obstacles and returns | |
| Patrol | Drives back and forth, written as a state machine | S |
| StayInside | Stays inside a taped border, using prioritised behaviours | S |
| GridCourier | Finds its way on a tape grid with blocked lines | S |
| Micromouse | Explores a maze and takes the shortest known way | S |
| FloorCleaner | Visits all free places of a room | S |
| RobotTalk | Exchanges messages between two robots, experimental | S |
| RobotDemo | Combines three behaviours in one sketch | |

## 5.Compatibility

| Example | What it does | |
| --- | --- | --- |
| OriginalInterface | Uses the original `NIBOburger.h` interface | |

## 6.Competition

See [Competitions](Competition.md) for the courses.

| Example | What it does | |
| --- | --- | --- |
| LineRace | Races on a closed line and stores the best lap | S |
| Sprint | Times one metre between two strips of tape | |
| SlipTest | Estimates wheel slip | |
| ShowResults | Shows stored results on the LEDs | |

## 7.AvrTechniques

| Example | What it does | |
| --- | --- | --- |
| LedRegisters | Compares library, Arduino functions and direct port access | |
| TimerInterrupt | Dims the LEDs with a timer interrupt | |
| CycleCounter | Measures the clock cycles of common operations | |
