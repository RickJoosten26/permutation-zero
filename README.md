# Source code for the bachelor Thesis of Rick Joosten

This repository contains the plain C source code for the permutation Zero, as well as an updated Xoodoo-plain.c to be able to benchmark it the same. It uses the libopencm3 submodule for this.

## Prerequisites

Ensure you have the following tools installed on your system:
- **ARM GNU Toolchain** (`arm-none-eabi-gcc`, etc.)
- **stlink** utility (provides `st-flash`)
- **screen** (for serial communication)
- **make**

## Building and Monitoring


Simply call `make` in either zero_base_implementation or Xoodoo-generic32. This will automatically build the libopencm3 submodule before building the permutation. The created .bin file can be flashed on the STM32 board by using `st-flash write Zero-plain.bin 0x8000000` or `st-flash write Xoodoo-plain.bin 0x8000000`.

To view the serial output of the board, you should connect a USB-to-serial adapter. Assuming this mounts to `/dev/ttyUSB0`, you can open the monitor at a baud rate of 115200 by using `sudo screen /dev/ttyUSB0 115200`

Update the APP_NAME in the Makefile to the implementation you want to benchmark (e.g. Zero-plain-OPTIMIZED)