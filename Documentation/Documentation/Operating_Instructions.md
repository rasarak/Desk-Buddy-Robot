# Operating Instructions

## Before Power-On
1. Place the robot on a flat, clear tabletop away from edges.
2. Check that all four wheels rotate freely.
3. Check battery polarity and connector condition.
4. Confirm OLED, MPU6050 and TTP223 connectors are seated correctly.
5. Make sure the firmware has valid local Wi-Fi and OpenWeather credentials.

## Power On
1. Connect the charged 3.7 V, 3000 mAh LiPo battery.
2. Turn on the external power switch.
3. The boot screen shows the last reset reason for 2 s (POWER ON after a normal switch-on; BROWNOUT means the supply dipped).
4. Keep the robot still on a level surface during MPU6050 startup calibration.
5. Wait for Wi-Fi connection and initial time/weather synchronization. The build tag (`v2.1 turnfix2`) is shown on the boot screen.

## Touch Controls (firmware v2.1 turnfix2)
| Gesture | Action |
|---|---|
| Single tap | Charming face + short happy wiggle |
| Double tap | Change facial mood |
| Triple tap | Toggle autonomous wandering ON/OFF |
| Hold 4 seconds | Cycle display page: Face → Clock → Weather |

## Motion Interaction
- Tilt the robot to make its eyes follow the tilt.
- Shake the robot (parked, or lifted while wandering) to make it DIZZY; after 1.5 s it turns ANGRY and backs up.
- While wandering, a tilt of more than 12° (front over a table edge, or lifting it) makes it SCARED: it backs away, then spins on the spot.
- Random moves while wandering: forward, backward, rotate left/right (spin on the spot), circle left/right (wide arc), 3 s each.

## Display Pages
- Face: animated eyes and expressions.
- Clock: time and date synchronized using NTP over Wi-Fi.
- Weather: temperature, feels-like temperature, humidity and weather description from OpenWeather.

## Charging
1. Turn the robot off before charging.
2. Connect a 5 V USB-C supply to the charger board (TP4056 + DW01A).
3. Red LED = charging (about 600 mA). Green LED = full (4.2 V).
4. Disconnect USB after charging is complete. Do not charge unattended.

## Troubleshooting
- No Wi-Fi: verify SSID/password and 2.4 GHz Wi-Fi availability.
- Weather unavailable: verify Wi-Fi and OpenWeather API key/network access.
- Clock says Syncing: wait for NTP connection; verify Wi-Fi.
- Robot does not move: check wandering mode (triple tap), battery charge, motor connectors and motor-driver power.
- Robot restarts while driving: read the reset reason on the boot screen. BROWNOUT = supply dip (charge the battery, check the power switch and wiring); POWER ON without switching = battery protection cut the power.
- OLED blank: check display connector, I²C wiring and supply voltage.
- Unexpected motion: switch off and inspect the touch sensor, motor wiring and firmware settings.

**Safety:** Do not lift or handle the robot while its wheels are moving. Keep fingers, cables and loose objects away from the wheels.
