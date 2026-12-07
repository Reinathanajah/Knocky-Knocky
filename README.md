<div align="center">
  <img src="assets/knocky_logo.png" width="260" alt="C and Arduino Stack Logo" />

  # Knocky-Knocky

  Bare-Metal Embedded C Secret Knock Door Lock Controller (ATmega328P)
</div>

Knocky-Knocky is a bare-metal Embedded C secret knock authentication controller targeting the ATmega328P (Arduino Uno, 16 MHz). Adapted from a FreeRTOS secret-knock state machine into register-level C11, the firmware directly configures hardware Timer1, external interrupt `INT0`, hardware USART0, and hardware TWI (I2C) to drive a PCF8574 20x4 LCD, status LEDs, and a door-lock relay actuator without floating-point arithmetic or blocking delays.

## Technical Stack

### Bare-Metal AVR Peripherals

- Hardware Timer (`src/hal_timer.c`): Timer1 in CTC mode (`TCCR1A/B`, `OCR1A = 249`, prescaler `64` via `F_CPU >> 6`) providing a deterministic `1 ms` tick (`TIMER1_COMPA_vect`) and `INT0` (`PD2`) falling-edge knock capture with `32 ms` (`1 << 5`) debounce into a power-of-two ring buffer
- Hardware UART (`src/hal_uart.c`): Bare-metal USART0 (`UBRR0`, `UCSR0A/B/C`, `UDR0`) at 115200 bps 8N1 (`U2X0` double speed) with interrupt-driven RX (`USART_RX_vect`) and non-blocking frame/overrun error checks
- Hardware I2C LCD (`src/hal_i2c_lcd.c`): Bare-metal TWI (`TWSR`, `TWBR = 72` for 100 kHz SCL, `TWCR`, `TWDR`) driving a 20x4 PCF8574 LCD (`0x27`) via 4-bit nibble shifting (`<< 4`) with bounded hardware wait guards

### FSM, Bitwise Matching, and Actuators

- XOR Serial Guard (`src/knock_fsm.c`): Non-blocking O(1) XOR comparison accepting strictly `'1'` or `'2'` from Serial Monitor while ignoring `\r`/`\n` and protecting `active_pattern` with a shadow XOR salt (`0xA5`)
- Fixed-Point Bitwise Matching: Normalizes recorded knock intervals to Q8 (`<< 8`) and validates against a 25% tolerance window computed via right shift (`>> 2`) for tempo-invariant recognition of Pattern 1 (7 knocks) and Pattern 2 (5 knocks)
- Actuators and Indicators (`src/board_pins.h`): Green LED (`PB0`/D8) and Door Lock Relay (`PB2`/D10) on `"Ketukan terverifikasi"`, Red LED (`PB1`/D9) on `"Salah Ketuk, wlee!!"` or `"Waktu habis"` before returning to `KNOCK_STATE_IDLE`

## Hardware Schematic and Wokwi Simulation

- KiCad Schematic: [`hardware/KnockyKnocky.kicad_sch`](hardware/KnockyKnocky.kicad_sch) (concise circuit schematic only)
- Wokwi Configuration: [`diagram.json`](diagram.json) and [`wokwi.toml`](wokwi.toml)

## Build and Verification

```bash
git clone https://github.com/Reinathanajah/Knocky-Knocky.git
cd Knocky-Knocky

# Run C11 host FSM unit tests under GCC and ASan/UBSan
make test
make sanitize

# Build bare-metal ATmega328P firmware via PlatformIO or avr-gcc
pio run
```
