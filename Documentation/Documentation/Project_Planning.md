# Project Planning

## Project Scope
Design and assemble a compact desk companion robot that can move autonomously on a tabletop, respond to touch and tilt/shake interactions, and display facial expressions, time and weather information.

## Objectives
1. Develop a four-wheel mobile platform using four N20 gear motors.
2. Control the motors through two L298N motor-driver IC/modules.
3. Read tilt and motion using an MPU6050.
4. Provide touch interaction using a TTP223 sensor.
5. Display face animations, clock and weather pages on an SH1106 OLED 1.3-inch.
6. Use a rechargeable 3.7 V, 3000 mAh LiPo battery.

## Schedule
| Period | Activity |
|---|---|
| Before midterm | Initial concept discussion and task allocation |
| 2–3 Nov 2026 | Main board v2.1 schematic, PCB and Gerber release |
| 10 Nov 2026 | Charger board (TP4056 + DW01A) PCB and Gerber |
| 22 Nov 2026 | Charger repaired and charging (Fault Log F-01) |
| 5 Dec 2026 | Main implementation and integration work started |
| 9 Dec 2026 | ERC/DRC on both boards, charger schematic drawn |
| 10 Dec 2026 | KiCad SPICE simulation; firmware fixes for resets, turning and shake detection (F-03 to F-06) |
| 10 Dec 2026 | Functional test: all subsystems work ([Test Results](../Testing/Test_Results.md)) |
| After 10 Dec 2026 | Presentation |

## Team Responsibilities
| Member | Responsibility |
|---|---|
| Korn Rasarak | GitHub repository setup, README and version/document management |
| Thepnimit Onchaiya | Hardware documentation, PCB/BOM files and design record organization |
| Kongphop Konghirun | Hardware design, physical assembly and firmware integration |
| Ploypetaii Khumpongpun | Presentation, visuals and presentation document |

Each member's own statement and confirmation is in [Individual Contribution](../Individual_Contribution/Individual_Contribution.md).

## Acceptance Criteria
The targets the finished robot must meet, and the results, are in [Acceptance Criteria](Acceptance_Criteria.md).

## Deliverables
- Main controller board design files, ERC/DRC results, Gerber/drill files and fabrication plots.
- TP4056 charger board design files, ERC/DRC results, Gerber/drill files and fabrication plots.
- Footprint proof, BOMs and assembly guide.
- Calculations and KiCad SPICE simulation of the power stages.
- Firmware source code and changelog.
- Test results, acceptance results and fault log.
- Project documentation and presentation.
