# NIBO Burger board support

Installation and usage are described in libraries/NiboBurgerLib/docs or at
https://github.com/emins1856/NiboBurgerLibrary.

## Source and licence notices

The core, variant and original platform recipes derive from the arduino16
directory of NiboRoboLib 3.6. The original source distribution is available
from https://download.nicai-systems.com/nibo/niborobolib_306.tgz.

- The Arduino/Wiring core source files carry LGPL notices, version 2.1 or later.
  See COPYING.LESSER. Original copyright and permission notices remain in place.
- CDC.cpp, HID.cpp, USBCore.cpp, USBCore.h and USBDesc.h carry Peter Barrett's
  permissive notices. Udp.h retains Bjoern Hartmann's MIT licence notice.
- The NIBO Burger variant is BSD-licensed by Nils Springob and nicai-systems.
  See LICENSE-nicai.txt and the header in variants/niboburger/pins_arduino.h.
- Changed in December 2026: wiring.c and timer0_time.h contain a Timer0 time
  base for 15 MHz. WInterrupts.c shares the external interrupts with the wheel
  encoders. main.cpp no longer includes the version header of the original core.
  The platform recipes are adapted from platform_167.txt and Arduino AVR Boards
  1.8.6 with link-time optimization. The USBasp recipes write flash only.

The full core source is supplied. The compiler, AVRDUDE, USB drivers, programmer
firmware and compiled robot firmware are separate from this source package.

