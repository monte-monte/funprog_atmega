# Funprog-ATMEGA - Programmer for WCH RiscV MCUs

This is a port of [funprog](https://github.com/cnlohr/ch32fun/tree/master/minichlink/funprog) - a programmer that supports all MCUs supported by [ch32fun](https://github.com/cnlohr/ch32fun/) and its programmer utility [minichlink](https://github.com/cnlohr/ch32fun/tree/master/minichlink/).

This firmware allows to use any Arduino UNO, Arduino Nano, Arduino Pro Micro, or any other compatible ATMEGA board to program and debug at reasonable speed RiscV chips made by WCH. The list of tested and supported chips includes CH32V003, CH32V002-7, CH32M007, CH32X035, CH32L103, CH32V103, CH32V203, CH32V208, CH32V305, CH32V307, CH571/3, CH570/2, CH582/3, CH584/5, CH591/2.

Unlike the previous funprog versions this firmware utilizes the only available communication interface on ATMEGA328P - UART. It uses default baud rate of 115200 with the option to switch to 500000 when requested by the host.

By default it uses **PB0**(D8) for **SWD** and **PB1**(D9) for **SWCLK**, pin **PD7** controls the power to a target board (you can use it directly to power the target if it fits the GPIO's current sourcing limit, or you can add a mosfet, if you don't need to control power from minichlink, simply connect the target to 3.3V or 5V pin of the Arduino).

## To use

Prebuilt binary is located in [bin](./bin/). You'll need a tool to flash it to your board, the most common (not sure if there is any other) is [AVRDUDE](https://github.com/avrdudes/avrdude).

Once you've flashed it connect SWD and SWCLK (if target needs it) pins. If you use a single wire RVSWD chip (CH32V003, CH32V002-7, CH32M007, CH570/2, CH584/5 and other newer chips) you have to connect SWD pin via a 1K resistor. Then you will need to use minichlink to program your CH32/CH5xx target like this:

``./minichlink -C funprog -c s:/dev/ttyUSB0 -w your_firmware.bin flash``

You will have to find the actual serial device name of your new programmer. Depending on UART adapter and/or OS it can be one of many different names.

### 5V vs 3.3V*

Please note that most of ATMEGA boards that run at 16MHz (which is required for this firmware to work) are working at 5V. And many WCH chips can only handle 3.3V on VCC and GPIO pins. As I was developing and testing this firmware I was running all my target boards at 3.3V and at the same time having 5V on GPIOs from ATMEGA. This made no impact, as far as a relatively brief test could tell, but please be aware that this is NOT RECOMMENDED and could potentially damage the chip you are programming. The one simple solution that can possibly mitigate the risk of damaging programming pins of 3.3V target is to use 1K inline resistors on both SWD and SWCLK lines (where applicable). Other choices are - making a proper level-shifter or modifying your ATMEGA board to run at 3.3V.

\**thanks Willmore*

## To build

First you need to get a copy of ch32fun as a submodule by doing ``git submodule update --init``. It contains common programmer logic for funprog.

Next, you need to have ``make`` and ``avr-gcc`` in your system. On Ubuntu this is covered by ``build-essential`` and ``gcc-avr, binutils-avr, avr-libc`` packages, AVRDUDE also can be installed via ``avrdude`` package. If you use any other OS you will have to find these by yourself. You can change default values in the [Makefile](./Makefile).

Doing ``make`` will build the firmware and automatically try to flash it. If you want to only build the *.elf* do ``make build``, if you need *.hex* file do ``make build_hex``.
