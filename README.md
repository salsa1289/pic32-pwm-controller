# Keypad-Controlled PWM LED Driver

A bare-metal embedded system built for BME538 Microprocessor Systems at Toronto Metropolitan University (Fall 2026). A 4×4 matrix keypad sets LED brightness on a PIC32MX460F512L; a 320×240 TFT displays the pending entry and active PWM duty cycle.

## Highlights

- Register-level C firmware, with an 80 MHz system clock and 40 MHz peripheral bus clock.
- Timer2 and Output Compare 1 generate a 1 kHz PWM signal with integer duty cycles from 0–100%.
- Matrix keypad scanning, 30 ms debounce, release detection, and validated numeric entry.
- RGB565 TFT rendering using an 8-bit parallel bus and a 320-byte scanline buffer, avoiding a 153,600-byte full framebuffer.
- Partial display updates transfer 13,440 bytes instead of 153,600 bytes for a single changed text line (91.25% fewer pixel bytes).

## Architecture

```mermaid
flowchart LR
  K["4×4 matrix keypad"] --> M["PIC32 firmware: scan, debounce, validate"]
  M --> P["Timer2 + OC1 PWM"]
  P --> L["LED + resistor"]
  M --> D["320×240 TFT feedback"]
```

| Interface | PIC32 pins |
| --- | --- |
| Keypad rows | RA4–RA7 |
| Keypad columns | RA9, RA10, RA14, RA15 |
| TFT data bus | RE0–RE7 |
| TFT control | RD4 (WR), RD5 (RD), RD7 (RST), RD9 (RS), RD10 (CS) |
| LED PWM | RD0 (OC1) |

The firmware disables JTAG to free shared keypad pins. The keypad columns must idle high; use the board's appropriate pull-up configuration. Press digits to enter a duty cycle, * to delete a digit, and # to confirm. Invalid entries retain the existing PWM setting.

## PWM configuration and original hardware results

With PBCLK = 40 MHz, a 1:4 Timer2 prescaler and PR2 = 9999, the nominal PWM period is 1 ms. OC1RS = 100 × duty percentage.

| Duty | OC1RS | Calculated on-time | Hardware observation |
| --- | ---: | ---: | --- |
| 25% | 2500 | 0.25 ms | TFT displayed 25%; LED on |
| 50% | 5000 | 0.50 ms | TFT displayed 50%; brighter LED |
| 75% | 7500 | 0.75 ms | TFT displayed 75%; brighter LED |
| 100% | 10000 | 1.00 ms | TFT displayed 100%; LED continuously on |

These are observations from the original project report; the waveform timing above is calculated, not an oscilloscope measurement.

## Hardware demonstration

The photographs below are extracted from the original project report and show the physical board at each duty setting. At 25%, a pending entry of 50 has not yet been confirmed, demonstrating that the applied duty remains unchanged.

| 25% duty | 50% duty |
| --- | --- |
| ![25% duty](docs/hardware-25pct.jpg) | ![50% duty](docs/hardware-50pct.jpg) |

| 75% duty | 100% duty |
| --- | --- |
| ![75% duty](docs/hardware-75pct.jpg) | ![100% duty](docs/hardware-100pct.jpg) |

## Input state sequence

```mermaid
flowchart TD
  A["Initialize peripherals; duty = 0%"] --> B["Main screen"]
  B --> C["Read debounced key"]
  C --> D{"Key"}
  D -->|Digit| E["Append if fewer than 3 digits"]
  D -->|Backspace| F["Delete last digit"]
  D -->|Confirm| G{"Entry 0–100?"}
  D -->|Other| B
  E --> B
  F --> B
  G -->|Yes| H["Update OC1RS; clear entry"]
  G -->|No| I["Show error; retain output"]
  H --> B
  I --> B
```

## Build and run

Create an MPLAB X standalone project for the PIC32MX460F512L using Microchip XC32, add [src/main.c](src/main.c), and build/program the EasyPIC Fusion v7 board with the matching keypad, LED and TFT wiring. The source is transcribed from the submitted report's appendix; the original hardware demonstration was successful, but this extracted copy has not been independently rebuilt on XC32.

## Contributions

- **Saif Alsabe:** PIC32 firmware design, including clock setup, keypad scanning and debounce, PWM configuration, numeric input validation and control logic; all project implementation except LCD integration.
- **Hassan Hanif:** TFT LCD integration and display driver.

Shared with permission as an academic portfolio project. This is an LED prototype, not a validated medical device.
