#!/bin/bash
set -e

SRC=${1:-main.c}

avr-gcc -mmcu=attiny85 -DF_CPU=8000000UL -Os -std=gnu99 -Wall -Wextra \
    -o build.elf "$SRC"
avr-objcopy -O ihex -R .eeprom build.elf build.hex
avr-size --format=avr --mcu=attiny85 build.elf

sudo avrdude -c stk500v1 -P /dev/ttyACM0 -b 19200 -p attiny85 \
    -U flash:w:build.hex:i

rm -f build.elf build.hex
