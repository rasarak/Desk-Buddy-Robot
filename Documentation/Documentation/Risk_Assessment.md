# Risk Assessment

| Risk | Possible effect | Mitigation |
|---|---|---|
| Battery polarity reversed | Board damage / short circuit | Verify connector polarity before connecting battery |
| LiPo overcharge or short circuit | Battery overheating or fire | Use a suitable protected LiPo and compatible TP4056 charger; do not leave charging unattended |
| Motor startup/reversal current too high | Voltage drop, XIAO reset or DW01A protection trip (seen in Fault Log F-03) | Firmware soft start: 200 ms brake + 250 ms PWM ramp; SPICE check of the boost; next revision: inductor Isat ≥ 4 A and VM bulk capacitor |
| L298N overheating | Driver failure or unstable operation | Provide airflow/heatsinking as required; stop if temperature rises abnormally |
| Robot reaches table edge | Fall and physical damage | MPU6050 tilt > 12° makes the robot back away (acceptance test AC-06); still operate on a clear surface and supervise |
| False tilt/shake readings | Robot reacts by itself (stops, backs up) | Tilt filter that ignores pauses (firmware v2.1 turnfix2, Fault Log F-06) |
| Loose wires/connectors | Intermittent operation or short circuit | Secure wiring and inspect connectors before power-up |
| Wi-Fi unavailable | Clock/weather synchronization or weather page unavailable | Provide Wi-Fi access; weather page reports no Wi-Fi if disconnected |
| API key / Wi-Fi credentials exposed | Unauthorized use or network privacy risk | Keep secrets out of public GitHub; use redacted firmware and local configuration |
| Incorrect PCB revision files | Fabrication or assembly mismatch | Keep schematic, PCB, Gerber and BOM on the same revision |
| Wrong sensor/display pin order | Peripheral not detected or damage | Verify module labels and pin order before connecting |

## General Safety
- Use the correct charger for the battery chemistry and cell count.
- Do not short battery terminals.
- Disconnect power before changing wiring.
- Do not operate near water, flammable materials or table edges.
- Stop operation if any component becomes unusually hot, smells abnormal or shows physical damage.
