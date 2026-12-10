# 01 Unpowered Inspection and First Power

Hard gate: power is applied only after every check in Part A passes and the current limit in Part B is approved. Fill one sheet per board.

Board: ☐ Main board v2.1  ☐ Charger board rev A Serial/photo ref: ________

## Part A: unpowered inspection (no battery, no USB)

| # | Check | Expected | Result | OK? |
|---|---|---|---|---|
| A1 | Visual: solder bridges, missing or tombstoned parts (use a magnifier) | None | | |
| A2 | Polarity: D1–D18 (cathode band), C3 and C13 (+ mark), U1–U5 pin 1, battery connector J5 | Matches assembly guide | | |
| A3 | Resistance VBAT (TP1) to GND (TP3) | No short (> 1 kΩ) | | |
| A4 | Resistance VM (TP2) to GND | No short (> 1 kΩ) | | |
| A5 | Resistance 5V (TP5) to GND | No short (> 100 Ω) | | |
| A6 | Resistance 3V3 (TP4) to GND | No short (> 100 Ω) | | |
| A7 | Charger: B+ (TP3) to B− (TP5), and VIN (TP1) to GND (TP2) | No short | | |
| A8 | Battery connector polarity checked with the meter before plugging in | + to BATT+ | | |

Inspected by: ____________ Date: ________ Signature: ____________

## Part B: staged first power with current limit

Use a bench supply set to 3.7 V in place of the battery (on J5), with the current limit below. Without a bench supply, use the battery with a USB/inline meter and switch off at once if the current is above the limit.

| Stage | Setup | Current limit | Expected | Measured current | Measured rail | OK? |
|---|---|---|---|---|---|---|
| B1 | Main board only: no XIAO, no motors, no modules | 100 mA | VM ≈ 7.0 V at TP2, 5V ≈ 5.0 V at TP5 | | | |
| B2 | + XIAO, OLED, MPU6050, TTP223 (motors unplugged) | 300 mA | 3V3 ≈ 3.3 V at TP4, boot screen on OLED | | | |
| B3 | + motors, wandering OFF (triple tap) | 500 mA | Idle current stable | | | |
| B4 | + motors, wandering ON, wheels lifted | 1.5 A | All wheels turn in the right direction | | | |
| B5 | Battery, robot on the floor | battery | No resets (see AC-09) | | | |
| B6 | Charger: USB-C 5 V, battery connected | USB | Red LED on, current ≈ 600 mA | | | |

Approved current limits by: ____________ Powered up by: ____________ Date: ________
