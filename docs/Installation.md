# Installation and uploading

## Boards Manager (recommended)

Follow the [three steps in the README](../README.md#installation). Boards Manager installs the board, the library and the matching compiler, and it shows when an update is available.

## Installing from ZIP files

Use this method if you cannot add the Boards Manager URL, for example because GitHub is blocked on a school computer.

1. In **Boards Manager**, install **Arduino AVR Boards**. It provides the compiler and the upload tool.
2. Download [NiboBurger-BoardSupport.zip](https://github.com/emins1856/NiboBurgerLibrary/releases/latest/download/NiboBurger-BoardSupport.zip).
3. Find your sketchbook folder in **File > Preferences** and extract the ZIP file into it. This file must then exist: `<sketchbook>/hardware/nibo/avr/boards.txt`.
4. Restart the IDE and select **Tools > Board > NIBO Burger Boards > NIBO Burger (ATmega16A, 15 MHz)**. The library is included.

[NiboBurgerLib-Arduino.zip](https://github.com/emins1856/NiboBurgerLibrary/releases/latest/download/NiboBurgerLib-Arduino.zip) contains only the library. Add it with **Sketch > Include Library > Add .ZIP Library**. You still need the board package. A library installed this way takes priority over the one included with the board, so remove or update it when you update the board.

## Uploading

The robot has a built-in USBasp programmer. Connect the USB cable, switch the robot on and click **Upload**. The IDE writes the sketch and verifies it. You do not need to select a port. **Upload Using Programmer** with **USBasp** does the same.

- **Windows** needs a USBasp driver once. The robot appears in Device Manager as *USBasp*. If it has a warning sign, install the libusb-win32 or libusbK driver for it with [Zadig](https://zadig.akeo.ie/).
- **Linux** may need a udev rule that gives your user access to USB device `16c0:05dc`.
- **macOS** needs no driver.

Uploading replaces the program on the robot. Stored calibrations and results are kept if the EESAVE fuse of the controller is set, as it was on the robot used during development. If your robot loses them, copy your results before uploading and calibrate again afterwards.

## Troubleshooting

| Problem | What to check |
| --- | --- |
| The board is not listed | The URL in Preferences is complete. After a ZIP installation, the `hardware` folder is directly inside the sketchbook. Restart the IDE. |
| `avrdude: could not find USB device` | The robot is switched on, the cable carries data and the driver is installed. |
| `NiboBurgerLib.h: No such file` | The NIBO Burger board is selected. |
| The robot does not drive | Jumper J6 (motor supply, see the kit manual) is set and the batteries are charged. |
| A movement stops after a second | The library detected a blocked wheel. Run MotorTest with the wheels lifted: the LEDs must change while a wheel turns. |
| Turns or distances are wrong | Run AutoCalibration or DriveCalibration. |
| Serial Monitor is empty | The USB socket is only a programmer. Serial output is on extension port X13. |

## Command line

```sh
URL=https://raw.githubusercontent.com/emins1856/NiboBurgerLibrary/main/package_niboburger_index.json
arduino-cli core update-index --additional-urls $URL
arduino-cli core install nibo:avr --additional-urls $URL
arduino-cli compile --fqbn nibo:avr:niboburger MySketch
arduino-cli upload --fqbn nibo:avr:niboburger MySketch
```
