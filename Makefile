CC       := gcc
CFLAGS   := -std=c11 -Wall -Wextra -Wpedantic -O2 -Isrc
SANFLAGS := -std=c11 -Wall -Wextra -Wpedantic -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -Isrc

AVR_CC   := avr-gcc
AVR_OBJ  := avr-objcopy
AVR_MCU  := atmega328p
AVR_FCPU := 16000000UL
AVR_FLG  := -std=c11 -mmcu=$(AVR_MCU) -DF_CPU=$(AVR_FCPU) -Os -Wall -Wextra -Wpedantic -Isrc

AVR_SRCS := src/main.c src/knock_fsm.c src/hal_timer.c src/hal_uart.c src/hal_i2c_lcd.c

.PHONY: test sanitize firmware clean

test:
	@mkdir -p build
	$(CC) $(CFLAGS) tests/test_knock_fsm.c src/knock_fsm.c -o build/test_knock_fsm
	./build/test_knock_fsm

sanitize:
	@mkdir -p build
	$(CC) $(SANFLAGS) tests/test_knock_fsm.c src/knock_fsm.c -o build/test_knock_fsm_san
	./build/test_knock_fsm_san

firmware:
	@mkdir -p build
	$(AVR_CC) $(AVR_FLG) $(AVR_SRCS) -o build/knocky_knocky.elf
	$(AVR_OBJ) -O ihex -R .eeprom build/knocky_knocky.elf build/knocky_knocky.hex

clean:
	rm -rf build
