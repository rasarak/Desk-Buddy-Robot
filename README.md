<img width="747" height="320" alt="Screenshot 2026-12-10 170542" src="https://github.com/user-attachments/assets/c95c567c-bd1f-4221-ba49-3d7307447ca2" />
<img width="747" height="320" alt="Screenshot 2026-12-10 170542" src="https://github.com/user-attachments/assets/64815b60-9e65-474e-9c14-eaac69f26ea8" />
# Desk Buddy Robot (IRIS)

A small 4-wheel desk companion robot. It wanders around a tabletop, reacts to touch, tilt and shake, shows animated eyes on an OLED, and displays the time and local weather. The project has two PCBs designed in KiCad: the **main controller board (v2.1)** and a **TP4056 + DW01A charger board (rev A)**.

Electronics Circuits Laboratory 091013107 – Project 2: Student PCB Project.

<p>

  <img width="300" height="400" alt="772263" src="https://github.com/user-attachments/assets/41cc093c-79ea-464d-8c92-543f40863335" />
<img width="300" height="400" alt="771189" src="https://github.com/user-attachments/assets/f6a31d8b-b616-434f-8cd5-d5e9b116be24" />

Assembled robot, front




<img width="300" height="400" alt="771188" src="https://github.com/user-attachments/assets/76aa60fa-7b0c-427e-90dc-c93af1a5c2e3" />
<img width="300" height="400" alt="robot_inside_assembled" src="https://github.com/user-attachments/assets/a0c11568-4f16-4a45-a9fc-6347c301b547" />

Inside: main board, battery and touch sensor




<img width="600" height="500" alt="768910" src="https://github.com/user-attachments/assets/80157794-c449-410c-a344-be10862d0bbc" />
<img width="300" height="400" alt="768909" src="https://github.com/user-attachments/assets/d80212f2-5ab6-42ab-9d60-6d7995890662" />
<img width="300" height="400" alt="main_board_closeup" src="https://github.com/user-attachments/assets/d16eed40-d5a8-4742-948e-ec54c1bc0249" />


Main board close-up
</p>

## Evidence index

Where each required item is in this repository.

| Required evidence | Where | Status |
|---|---|---|
| Scope and acceptance criteria | [Project_Planning](Documentation/Project_Planning.md), [Acceptance_Criteria](Documentation/Acceptance_Criteria.md) | Done |
| Team responsibilities, schedule, block diagram, power budget, risk review | [Project_Planning](Documentation/Project_Planning.md), [Block diagram](Documentation/Block_Diagram_Notes.md), [Power_Budget.xlsx](Documentation/Power_Budget.xlsx) (design and SPICE values), [Risk_Assessment](Documentation/Risk_Assessment.md) | Done |
| Datasheet-based schematic, test points, named interfaces | [robot.pdf](Hardware/Main_Board/robot.pdf), [tp4056.pdf](Hardware/TP4056_Charger/tp4056.pdf) (TP1–TP5 on the main board, TP1–TP6 on the charger) | Done |
| Calculations and KiCad SPICE | [SPICE_Results.pdf](Simulation/SPICE_Results.pdf), KiCad projects in [Simulation](Simulation/) | Done |
| KiCad PCB, footprint proof, ERC/DRC | `Hardware/*/*.kicad_pcb`, [Footprint_Proof](Hardware/Footprint_Proof.md), [ERC_DRC_Results.pdf](Hardware/ERC_DRC_Results.pdf) and `.rpt` files | Done |
| Fabrication plots, Gerber and drill files | `Hardware/*/Fabrication/` (as-fabricated Gerber/drill, 1:1 layer plots), [Gerber_Check](Hardware/Gerber_Check.md) | Done |
| BOM and assembly record | [BOM_Rev2.1](Hardware/Main_Board/BOM_Rev2.1.pdf), [BOM_TP4056.csv](Hardware/TP4056_Charger/BOM_TP4056.csv), [Assembly_Guide_v2.1.pdf](Hardware/Main_Board/Assembly_Guide_v2.1.pdf), [Images](Images/), [Fault_Log](Documentation/Fault_Log.md) | Done |
| Subsystem and full-system tests | [Test_Results](Testing/Test_Results.md) | Done: all subsystems work |
| Fault log and acceptance results | [Fault_Log](Documentation/Fault_Log.md), [Acceptance_Criteria](Documentation/Acceptance_Criteria.md) | Done: all criteria pass |
| Reproducible hardware and firmware versions | Main board v2.1, charger rev A, firmware `v2.1 turnfix2` ([CHANGELOG](Firmware/CHANGELOG.md)) | Done |
| Presentation and individual contribution | `Presentation/`, [Individual_Contribution](Individual_Contribution/Individual_Contribution.md) | To add / sign |

## Main features

- Random wandering on a tabletop: forward, backward, spin left/right, wide circles.
- Table-edge reaction: a tilt of more than 12° makes it back away.
- Shake to make it dizzy, touch gestures for moods, wandering on/off and display pages.
- Animated eyes, clock (NTP over Wi-Fi) and weather (OpenWeather) on a 1.3-inch SH1106 OLED.
- Four N20 gear motors driven by two L298N H-bridges.
- 3.7 V, 3000 mAh Li-ion battery, charged over USB-C by the team's own charger board.

## Hardware

| Board | Size | Layers | Main parts |
|---|---|---|---|
| Main controller v2.1 | 100 × 50 mm | 2 | XIAO ESP32-S3 Sense, MT3608 boost, AMS1117-5.0, 2 × L298N, headers for OLED / MPU6050 / TTP223 |
| Charger rev A | 35 × 25 mm | 1 | TP4056 (600 mA), DW01A + 2 × AO3400A protection, USB-C, red/green LEDs |


<img width="3000" height="2122" alt="491024de-5582-4d27-ab19-1c60de3d2b9a" src="https://github.com/user-attachments/assets/e3493d4a-36fd-4e58-8b1a-5bd02acf9eca" />




<img width="3000" height="2122" alt="Screenshot 2026-12-10 165346" src="https://github.com/user-attachments/assets/82c6860f-74af-4967-adf6-290c89ebbe17" />


### Power path

1. Battery (J5) → charger board protection (DW01A) → J6 → power switch J7 → **VBAT** (TP1).
2. MT3608 boost: VBAT → **VM 7.0 V** (TP2) for the L298N motor supply. VM = 0.6 V × (1 + 107 kΩ / 10 kΩ) = 7.02 V.
3. AMS1117-5.0: VM → **5 V** (TP5) for the XIAO (through D2) and the L298N logic.
4. XIAO 3.3 V output → **3V3** (TP4) for the OLED, MPU6050 and TTP223. GND is TP3.

### Pin map (XIAO ESP32-S3)

| Function | Pins |
|---|---|
| Motor PWM (M1–M4, IN1/IN2 each) | D3/D2, D1/D0, D10/D9, D8/D5 |
| I²C (OLED, MPU6050) | SDA D6, SCL D7 |
| TTP223 touch | D4 |

## Simulation
<img width="747" height="322" alt="Screenshot 2026-12-10 170515" src="https://github.com/user-attachments/assets/c5fd3943-aeed-469f-a08f-5be146a294dc" />

<img width="746" height="322" alt="Screenshot 2026-12-10 170600" src="https://github.com/user-attachments/assets/82a3d710-3086-4c6c-92e3-8af6b04568a8" />

<img width="747" height="320" alt="Screenshot 2026-12-10 170542" src="https://github.com/user-attachments/assets/d67fbb8c-42f4-4c10-9672-062b44bc0650" />

<img width="746" height="322" alt="Screenshot 2026-12-10 170600" src="https://github.com/user-attachments/assets/34818ae7-24a5-417c-8bd0-e51695290616" />

<img width="746" height="322" alt="Screenshot 2026-12-10 170614" src="https://github.com/user-attachments/assets/b2e60b33-bd72-4607-8695-f029c72cd35e" />











KiCad 10 SPICE (ngspice) transient simulations of the power chain (battery → MT3608 → AMS1117) and the charger's small circuits (LEDs, USB-C CC resistors, DW01A filter). The rail voltages and charger values agree with the hand calculations within about 1 %; the battery current is about 12 % higher in the simulation because the switch model has more loss than a real MT3608. The simulation also showed that the battery current at motor start (3.65 A peak) is above the L1 rating and the DW01A limit, which led to the firmware soft start (Fault Log F-03). Report: [SPICE_Results.pdf](Simulation/SPICE_Results.pdf).

## Firmware

Source: [`Firmware/Desk_Buddy_Robot_v2.1_turnfix2.ino`](Firmware/Desk_Buddy_Robot_v2.1_turnfix2.ino). The build tag `v2.1 turnfix2` is shown on the boot screen. Changes between versions are in the [CHANGELOG](Firmware/CHANGELOG.md).

Board package: ESP32 by Espressif (board XIAO_ESP32S3). Libraries: WiFi, HTTPClient, Wire (ESP32 core), Arduino_JSON, Adafruit_GFX, Adafruit_SH110X, MPU6050_tockn.

Before uploading, set `WIFI_SSID`, `WIFI_PASSWORD`, `OPENWEATHER_API_KEY` and `CITY` in your local copy. **Never commit real Wi-Fi credentials or API keys.**

### Touch gestures

| Gesture | Action |
|---|---|
| Single tap | Charming face and a short happy wiggle |
| Double tap | Next facial mood |
| Triple tap | Wandering on / off |
| Hold 4 s | Next display page: face → clock → weather |
| Shake | DIZZY, then ANGRY (backs up) |
| Tilt > 12° while wandering | SCARED: backs away, then spins on the spot |

Full instructions: [Operating_Instructions](Documentation/Operating_Instructions.md).

## Repository structure

```text
Desk_Buddy_Robot/
├── README.md
├── Documentation/        planning, acceptance criteria, block diagram, power budget, risks, fault log, operating instructions
├── Hardware/
│   ├── ERC_DRC_Results.pdf
│   ├── Footprint_Proof.md
│   ├── Gerber_Check.md   fabricated Gerbers compared with the final KiCad files
│   ├── Main_Board/       KiCad project, schematic PDF, ERC/DRC reports, BOM, assembly guide
│   │   └── Fabrication/  Gerber + drill (zip, as fabricated), 1:1 fabrication plots (PDF)
│   └── TP4056_Charger/   KiCad project, schematic PDF, ERC/DRC reports, BOM, manual
│       └── Fabrication/  Gerber + drill (zip, as fabricated), 1:1 fabrication plots (PDF), DIY etching sheet
├── Simulation/           KiCad SPICE projects, plots, data and report
├── Firmware/             Arduino sketch and changelog
├── Testing/              test results
├── Images/               photos of the assembled robot
└── Individual_Contribution/
```

## Team

| Member | Main responsibility |
|---|---|
| Korn Rasarak | GitHub repository, README and version/document management |
| Thepnimit Onchaiya | Hardware documentation, PCB/BOM release files and design records |
| Kongphop Konghirun | Hardware design, prototype assembly and firmware integration |
| Ploypetaii Khumpongpun | Presentation, project visuals and final presentation document |

## Safety

- Run the robot on a clear, flat surface and supervise it near table edges.
- Check battery polarity before connecting it. Use only a protected 1-cell Li-ion/LiPo battery.
- Do not charge unattended. Turn the robot off before charging.
- Stop using the robot if the battery, motor drivers or regulator get unusually hot.
