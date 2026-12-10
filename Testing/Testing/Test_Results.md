# Test Results

Functional test of the assembled robot (main board v2.1, charger rev A, firmware v2.1 turnfix2), 10 Dec 2026. Every subsystem works.

| Subsystem | Test | Result |
|---|---|---|
| Power: MT3608 boost, AMS1117 5 V | Robot powers up from the battery; motors and logic run | Works |
| Charger: TP4056 + DW01A | Charges the battery over USB-C; battery ends at about 4.17 V | Works |
| XIAO ESP32-S3 + OLED | Boot screen, animated face, clock and weather pages | Works |
| Wi-Fi | Connects, time and weather update | Works |
| MPU6050 | Eyes follow tilt; shake → DIZZY; tilt while wandering → SCARED | Works |
| TTP223 touch | Single, double, triple tap and 4 s hold | Works |
| Motors: 2 × L298N, 4 × N20 | Forward, backward, rotate, circle | Works |
| Full system | Wanders on the floor; no resets with the battery at 3.9 V after the soft-start fix ([Fault Log](../Documentation/Fault_Log.md) F-03) | Works |

Problems found during testing and how they were fixed are in the [Fault Log](../Documentation/Fault_Log.md).

Tested by: ____________________
