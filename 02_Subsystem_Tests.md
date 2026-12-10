# 02 Subsystem Tests

Test each subsystem on its own before the full-system test. Each block is signed by the person who ran it. Expected values come from the design calculations and the [SPICE results](../Simulation/SPICE_Results.pdf).

Firmware build tag on the boot screen: ______________ Battery voltage at start: ______ V

## S1 Boost converter (MT3608)

| Test | Expected | Measured | OK? |
|---|---|---|---|
| VM at TP2, motors stopped | 7.02 V calc (6.65–7.35 V) | | |
| VM at TP2, robot wandering | 7.0 V, dips stay above 6.3 V | | |
| MT3608 / L1 temperature after 10 min | < 60 °C | | |

Tested by: ____________ Date: ______ Signature: ____________

## S2 5 V regulator (AMS1117-5.0)

| Test | Expected | Measured | OK? |
|---|---|---|---|
| 5V at TP5 | 5.00 V (4.85–5.15 V) | | |
| AMS1117 temperature after 10 min | < 60 °C (calc 0.30 W) | | |

Tested by: ____________ Date: ______ Signature: ____________

## S3 Charger board (TP4056 + DW01A)

| Test | Expected | Measured | OK? |
|---|---|---|---|
| Red LED while charging | On | | |
| Green LED when full | On | | |
| Charge current | ≈ 600 mA | | |
| End-of-charge voltage at B+ | 4.16–4.24 V | | |
| Charges with USB-C plug both ways round | Yes | | |
| TP4056 temperature while charging | < 60 °C | | |

Tested by: ____________ Date: ______ Signature: ____________

## S4 Controller and display (XIAO ESP32-S3, SH1106 OLED)

| Test | Expected | Measured | OK? |
|---|---|---|---|
| Boot screen shows build tag and reset reason | Yes | | |
| Wi-Fi connects | Clock page shows time | | |
| Weather page | Temperature and description | | |

Tested by: ____________ Date: ______ Signature: ____________

## S5 Sensors (MPU6050, TTP223)

| Test | Expected | Measured | OK? |
|---|---|---|---|
| Tilt the robot: eyes follow | Yes | | |
| Shake while parked | DIZZY | | |
| Single / double / triple tap / 4 s hold | Charming / next mood / wander on-off / next page | | |

Tested by: ____________ Date: ______ Signature: ____________

## S6 Motors and drivers (L298N × 2, N20 × 4)

| Test (wheels lifted) | Expected | Measured | OK? |
|---|---|---|---|
| FORWARD | All 4 wheels forward | | |
| BACKWARD | All 4 wheels backward | | |
| ROTATE LEFT | Left wheels back, right wheels forward | | |
| CIRCLE LEFT | All forward, right side faster | | |
| L298N temperature after 10 min wandering | < 60 °C | | |

Tested by: ____________ Date: ______ Signature: ____________
