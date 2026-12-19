# Flash chess timer - firmware

Repeating interval buzzer for timed flash chess rounds.
3 s buzz, then 10 / 20 / 30 s of silence, repeating until stopped.

ATtiny85-20SU, 8 MHz internal RC, ~776 bytes.

## Operation

    Power-up   LED2 blinks 1/2/3 to show the saved setting
    TIME       idle only. Cycles 10 -> 20 -> 30 s, confirmed by
               1/2/3 blinks. Saved to EEPROM, survives power-off
    START      begins the cycle, LED1 solid. Press again to stop

## Build and flash

### Toolchain (once, Arch)

    sudo pacman -S avr-gcc avr-libc avrdude arduino-cli

### Programmer (once)

Arduino Uno running the ArduinoISP sketch:

    arduino-cli config init
    arduino-cli core install arduino:avr
    mkdir -p ~/ArduinoISP && cd ~/ArduinoISP
    curl -O https://raw.githubusercontent.com/arduino/arduino-examples/main/examples/11.ArduinoISP/ArduinoISP/ArduinoISP.ino
    arduino-cli compile -b arduino:avr:uno .
    arduino-cli upload -b arduino:avr:uno -p /dev/ttyACM0 .

Then fit a 10 uF cap between the Uno's RESET and GND, negative leg to
GND. This blocks auto-reset. Remove it to reflash the Uno itself.

### Wiring

    D10 -> pin 1   RESET / PB5
    D11 -> pin 5   MOSI  / PB0
    D12 -> pin 6   MISO  / PB1
    D13 -> pin 7   SCK   / PB2
    5V  -> pin 8   VCC
    GND -> pin 4   GND

### Check the link

    sudo avrdude -c stk500v1 -P /dev/ttyACM0 -b 19200 -p attiny85 -v

Must report signature 0x1e930b. Anything else is wiring or power -
fix that before going further.

### Fuses, once per chip

    sudo avrdude -c stk500v1 -P /dev/ttyACM0 -b 19200 -p attiny85 \
      -U lfuse:w:0xE2:m

### Build and flash

    ./flash.sh

or, without the script:

    avr-gcc -mmcu=attiny85 -DF_CPU=8000000UL -Os -std=gnu99 \
        -Wall -Wextra -o build.elf main.c
    avr-objcopy -O ihex -R .eeprom build.elf build.hex
    avr-size --format=avr --mcu=attiny85 build.elf
    sudo avrdude -c stk500v1 -P /dev/ttyACM0 -b 19200 -p attiny85 \
        -U flash:w:build.hex:i

Expect about 776 bytes. Substitute selftest.c for main.c to flash the
diagnostic instead.

### Notes

The fuse write clears CKDIV8 so the part runs at 8 MHz instead of
1 MHz. Write lfuse only. Writing hfuse risks setting RSTDISBL or
DWEN, which leaves the chip recoverable only with a 12 V programmer.

Do not hold any button during programming - PB0 and PB2 are MOSI
and SCK. Power from one source only, never the Uno and USB-C together.

## Calibration

The internal RC is spec'd at +/-10%, typically 1-2% at fixed 5 V and
room temperature. To remove it:

1. Probe PB4 during a buzz. Nominal is 2703 Hz.
2. Scale MS_PER_SEC by the measured ratio.
   2760 Hz measured -> 1000 * 2760 / 2703 = 1021.
3. Reflash, then check a 30 s interval against a stopwatch.

Once per chip at assembly. Record the value against the serial number
if this goes to more than one club.

## Hardware requirements

These are not optional. Without them the rail collapses when the tone
starts and the buzz cuts out part way through - which presents as a
firmware bug and is not one.

  - 100 nF ceramic across ATtiny pins 8 and 4, touching the chip
  - 220-470 uF across the LM386 supply
  - 10k/1k divider between PB4 and the LM386 input. Direct drive
    clips the amp into the rails for the whole buzz
  - Zobel network, 10 ohm + 47 nF from LM386 pin 5 to ground.
    LM386s oscillate into a voice coil without it
  - 5.1k on each of CC1 and CC2 to GND, or a USB-C source will
    never enable VBUS

## Files

    main.c        firmware
    selftest.c    unattended diagnostic, see header comment
    flash.sh      build and flash

selftest.c reports the reset cause on LED1, checks tick rate against
a 1 Hz reference, exercises the tone, and shows the button pin levels.
Flash it when something misbehaves and you want to know whether the
fault is firmware or hardware.
