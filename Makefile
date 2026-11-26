all: flash

TARGET:=atmega_funprog
TARGET_MCU:=atmega328p
AVRDUDE:=avrdude
SERIAL:=/dev/ttyUSB0
COMPILER_PREFIX:=avr-

FILES_TO_COMPILE:=$(TARGET).c atmegafun.c embedlibc.c

CFLAGS=-DF_CPU=16000000 -Wall -Wno-unused-parameter -Wno-sign-compare -Wextra -O1 -mmcu=$(TARGET_MCU) -I.
LDFLAGS+=-lgcc -Wl,--print-memory-usage

$(TARGET).elf : $(FILES_TO_COMPILE)
	$(COMPILER_PREFIX)gcc $(CFLAGS) $(LDFLAGS) $(FILES_TO_COMPILE) -o $(TARGET).elf
	
$(TARGET).hex : $(TARGET).elf
	$(COMPILER_PREFIX)objcopy -O ihex -R .eeprom $(TARGET).elf bin/$(TARGET).hex

build : $(TARGET).elf

build_hex : $(TARGET).hex

flash: $(TARGET).elf
	$(AVRDUDE) -c arduino -P $(SERIAL) -p $(TARGET_MCU) -Uflash:w:$(TARGET).elf:e -v

clean:
	rm -f $(TARGET).elf
