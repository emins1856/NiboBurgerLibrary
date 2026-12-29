# NiboBurgerLib

An Arduino library and board package for the NIBO Burger robot. It works with Arduino IDE 2 and lets the robot drive set distances and angles, follow lines and walls, avoid obstacles, recognise colours and solve mazes.

```cpp
#include <NiboBurgerLib.h>
using namespace NiboBurger;

void setup()
{
    begin();
    waitForButton();
    driveDistance(200); // 200 mm forward
    turn(90);           // quarter turn to the left
}

void loop()
{
}
```

The library is made for the standard robot with an ATmega16A at 15 MHz. Sketches written for the original `NIBOburger.h` library still compile.

## Download

The easiest way to install is through [Boards Manager](#installation), which downloads everything for you. You can also download the files directly:

| Download | Use it for |
| --- | --- |
| [NiboBurger-BoardSupport.zip](https://github.com/emins1856/NiboBurgerLibrary/releases/latest/download/NiboBurger-BoardSupport.zip) | Installing the board and the library by hand |
| [NiboBurgerLib-Arduino.zip](https://github.com/emins1856/NiboBurgerLibrary/releases/latest/download/NiboBurgerLib-Arduino.zip) | Adding only the library with **Add .ZIP Library** |
| [NiboBurgerSimulator.html](https://github.com/emins1856/NiboBurgerLibrary/releases/latest/download/NiboBurgerSimulator.html) | Trying sketches in the browser, without a robot |

All versions are on the [releases page](https://github.com/emins1856/NiboBurgerLibrary/releases).

## Installation

1. In Arduino IDE 2, open **File > Preferences** and add this line to **Additional boards manager URLs**:

   ```
   https://raw.githubusercontent.com/emins1856/NiboBurgerLibrary/main/package_niboburger_index.json
   ```

2. Open **Tools > Board > Boards Manager**, search for **NIBO Burger** and click **Install**. This also installs the compiler, the upload tool and the library.
3. Select **Tools > Board > NIBO Burger Boards > NIBO Burger (ATmega16A, 15 MHz)**.

The [installation guide](docs/Installation.md) covers the ZIP files, USB drivers and common problems.

## First steps

1. Open **File > Examples > NiboBurgerLib > 1.Basics > Blink**.
2. Connect the robot with its USB cable and switch it on. On Windows, install the [USBasp driver](docs/Installation.md#uploading) first.
3. Click **Upload**. There is no port to select.
4. Lift the wheels off the ground and try **2.Driving > MotorTest**.
5. Run **3.Sensors > FloorCalibration** before you follow lines or read colours, and **2.Driving > AutoCalibration** before you rely on distances and angles.

> Keep the wheels off the ground whenever you upload a sketch that drives.

There are 49 examples, from blinking an LED to a maze solver. See the [list of examples](docs/Examples.md).

## Features

- **Driving:** distances in millimetres, turns in degrees, arcs, constant speed and movements that run in the background
- **Navigation:** position estimate, driving to points, paths and ways around obstacles
- **Sensors:** line and wall following, obstacle detection, colour recognition
- **Mazes and grids:** crossings, alignment with lines and walls, a flood-fill maze solver
- **Calibration:** wheels, motors and floor sensors, stored on the robot
- **Racing:** lap timer, line racer and stored results
- **Tools:** a browser simulator and a Python script that copies measurements to a PC

The motors stay off after `begin()`, and a movement stops by itself when a wheel is blocked for about a second.

## Documentation

| Document | Content |
| --- | --- |
| [Installation](docs/Installation.md) | Setup, uploading, troubleshooting |
| [Examples](docs/Examples.md) | What each example does |
| [API reference](docs/API.md) | All functions and classes |
| [Simulator](docs/Simulator.md) | Running sketches without a robot |
| [PC tool](docs/PCTool.md) | Recordings, reports and charts |
| [Scripts](docs/Scripts.md) | Moving the robot with short text commands |
| [Competitions](docs/Competition.md) | Standard courses and rankings |
| [Hardware](docs/Hardware.md) | Pins, timers, memory and the drive controller |
| [Migration](docs/Migration.md) | Moving from the original library or an earlier version |
| [Changelog](CHANGELOG.md) | Changes in each version |

## Repository

| Folder | Content |
| --- | --- |
| `src/` | Library source |
| `examples/` | Example sketches |
| `hardware/nibo/avr/` | Board package: Arduino core, pin definitions, build settings |
| `simulator/` | Source of the browser simulator |
| `tools/` | PC tool |
| `docs/` | Documentation |

## Testing status

All examples compile, and the driving, sensor and navigation functions have been tested in simulation. The functions that were tried on a real NIBO Burger worked, but there is no list of them, and distances, angles and speeds have **not been measured** on the robot. Calibrate your robot before you rely on exact values.

Please report problems in the [issue tracker](https://github.com/emins1856/NiboBurgerLibrary/issues).

## Licence and credits

NiboBurgerLib is based on NiboRoboLib 3.6 by Nils Springob and nicai-systems and is published under the same [BSD licence](LICENSE). The Arduino core in the board package is covered by the LGPL and other licences, see the [third-party notices](THIRD_PARTY_NOTICES.md).

NIBO is a product of nicai-systems. This is an independent project.
