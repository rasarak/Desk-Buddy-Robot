# Firmware changelog

Current version: **v2.1 turnfix2** (`Desk_Buddy_Robot_v2.1_turnfix2.ino`). The build tag is shown on the boot screen and printed in the Serial Monitor, so the version running on the robot can always be checked.

| Build tag | Date | Changes | Why (see [Fault Log](../Documentation/Fault_Log.md)) |
|---|---|---|---|
| v2.1 turns-2 | before 10 Dec 2026 | Arc turns for ROTATE/CIRCLE, WIGGLE removed from random moves, shake filter for the robot's own wheel jolts | Smoother turns on smooth floors |
| v2.1 softstart | 10 Dec 2026 | 200 ms brake before any wheel is driven again (was 40 ms, and 0 ms after a stop), 250 ms PWM ramp, reset reason shown on the OLED at boot | F-03: XIAO reset when the robot reversed and turned on the floor |
| v2.1 turnfix | 10 Dec 2026 | ROTATE spins on the spot (CIRCLE stays a wide arc); a shake while IRIS is lifted or scared uses the normal shake threshold | F-04: turns too weak; F-05: lifting and shaking did not make IRIS dizzy |
| v2.1 turnfix2 | 10 Dec 2026 | Own tilt filter for edge / pick-up detection that ignores pauses; MPU6050 keeps updating during motor brake/ramp waits | F-06: IRIS turned dizzy or scared by itself after a stop or a turn |

## Before uploading

1. Install the ESP32 board package and the libraries listed in the [README](../README.md#firmware).
2. Set `WIFI_SSID`, `WIFI_PASSWORD`, `OPENWEATHER_API_KEY` and `CITY` in your local copy. Never commit real credentials.
3. Board: XIAO_ESP32S3. After upload, check the boot screen shows the build tag above.

## Main tuning constants

| Constant | Value | Effect |
|---|---|---|
| `MOTOR_REVERSE_BRAKE_MS` | 200 | Brake time before a wheel is driven again |
| `MOTOR_RAMP_STEPS` × `MOTOR_RAMP_STEP_MS` | 10 × 25 ms | PWM ramp at every start/reverse |
| `TURN_OUTER_DUTY` / `CIRCLE_INNER_DUTY` | 255 / 190 | CIRCLE arc (lower inner = tighter; keep ≥ 120) |
| `SHAKE_THRESHOLD` / `SHAKE_THRESHOLD_DRIVING` | 10 / 25 | Shake needed for DIZZY with wheels still / driving |
| `tiltThreshold` | 12° | Tilt that counts as a table edge while wandering |
