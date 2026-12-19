# Chess clock V2 - ATtiny85-20S, plain superloop, no RTOS. Build with avr-gcc + avr-libc + Make.
TARGET  = chess-clock-v2
BUILD   = build
BSP     = bsp/attiny85

SRCS = app/main.c app/interval.c app/timekeep.c \
       drivers/buttons.c drivers/leds.c drivers/tone.c drivers/timebase.c

INC  = -Iconfig -I$(BSP) -Idrivers -Iapp

MCU     = attiny85
F_CPU   = 8000000UL
CC      = avr-gcc
OBJCOPY = avr-objcopy
SIZE    = avr-size
GDB     = avr-gdb
CFLAGS  = -mmcu=$(MCU) -DF_CPU=$(F_CPU) -Os -g -std=gnu11 -Wall -Wextra -Werror \
          -ffunction-sections -fdata-sections $(INC)
LDFLAGS = -mmcu=$(MCU) -Wl,--gc-sections -Wl,-Map=$(BUILD)/$(TARGET).map

OBJS = $(addprefix $(BUILD)/,$(SRCS:.c=.o))

# Programmer: usbasp (default) or Arduino-as-ISP: make flash PROGRAMMER=stk500v1 PORT=/dev/ttyUSB0 BAUD=19200
PROGRAMMER ?= stk500v1
PORT       ?= /dev/ttyACM0
BAUD       ?= 19200
AVRDUDE     = avrdude -c $(PROGRAMMER) -p t85 -P $(PORT) $(if $(filter stk500v1 arduino,$(PROGRAMMER)),-b $(BAUD))

# Fuses: internal 8 MHz RC, no CKDIV8, BOD 4.3 V, EESAVE (keeps the timing trim), RESET stays RESET (ISP works).
LFUSE = 0xE2
HFUSE = 0xD4
EFUSE = 0xFF

all: $(BUILD)/$(TARGET).elf

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -MMD -c $< -o $@

$(BUILD)/$(TARGET).elf: $(OBJS)
	$(CC) $(LDFLAGS) $(OBJS) -o $@
	$(OBJCOPY) -O ihex -R .eeprom $@ $(BUILD)/$(TARGET).hex
	$(SIZE) $@

flash: $(BUILD)/$(TARGET).elf
	$(AVRDUDE) -U flash:w:$(BUILD)/$(TARGET).hex:i

fuses:
	$(AVRDUDE) -U lfuse:w:$(LFUSE):m -U hfuse:w:$(HFUSE):m -U efuse:w:$(EFUSE):m

# No UART and no free pin on this board: the LEDs are the console (see README "What you should see").
term:
	@echo "No serial console on the ATtiny85 board: watch D4 (status) and D5 (cue). See README."

# Simulator debug (optional): Terminal 1: make ocd   Terminal 2: make gdb. Needs simavr.
ocd:
	@command -v simavr >/dev/null || { echo "Install simavr for simulated debugging (no on-chip debug over ISP)."; exit 0; }; \
	simavr -m $(MCU) -f 8000000 -g $(BUILD)/$(TARGET).elf
gdb: $(BUILD)/$(TARGET).elf
	$(GDB) $< -ex "target remote :1234"

test:
	@mkdir -p $(BUILD)/host
	gcc -std=c11 -Wall -Wextra -Werror -O2 -Iconfig -Iapp -Idrivers tests/host/test_buttons.c drivers/buttons.c -o $(BUILD)/host/test_buttons
	./$(BUILD)/host/test_buttons
	gcc -std=c11 -Wall -Wextra -Werror -O2 -Iconfig -Iapp -Idrivers tests/host/test_interval.c app/interval.c drivers/buttons.c -o $(BUILD)/host/test_interval
	./$(BUILD)/host/test_interval
	gcc -std=c11 -Wall -Wextra -Werror -O2 -Iconfig -Iapp -Idrivers tests/host/test_timekeep.c app/timekeep.c -o $(BUILD)/host/test_timekeep
	./$(BUILD)/host/test_timekeep

clean:
	rm -rf $(BUILD)

-include $(OBJS:.o=.d)
.PHONY: all flash fuses ocd gdb term test clean
