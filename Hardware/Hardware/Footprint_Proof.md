# Footprint Proof

Every footprint on both boards, matched to the package in the part's datasheet. The "From PCB" columns were read from the final KiCad files (`robot.kicad_pcb`, `tp4056.kicad_pcb`). Physical proof: the boards were fabricated from these footprints and every part was soldered on directly with no rework of the land patterns, and both boards work ([Test Results](../Testing/Test_Results.md)).

## Main board (N20 4WD controller v2.1)

| Ref | Part | Datasheet package | KiCad footprint | From PCB: pads, pitch | Fitted on fabricated board |
|---|---|---|---|---|---|
| U1 | Seeed XIAO ESP32-S3 Sense | 2 × 7 pins, 2.54 mm pitch | n20robot:XIAO_ESP32S3_Sense (custom) | 14 pads, 2.54 mm, rows 15.24 mm apart | ✓ |
| U2 | MT3608 | SOT-23-6, 0.95 mm pitch | Package_TO_SOT_SMD:SOT-23-6 | 6 pads, 0.95 mm | ✓ |
| U3, U4 | L298N | Multiwatt-15 vertical, 1.27 mm lead pitch, 2 staggered rows | TO-220-15_P2.54x2.54mm_StaggerOdd_Lead4.58mm_Vertical | 15 pads, 1.27 mm step, rows 5.08 mm apart, 1.0 mm drill | ✓ |
| U5 | AMS1117-5.0 | SOT-223, 2.3 mm pitch + tab | Package_TO_SOT_SMD:SOT-223-3_TabPin2 | 4 pads, 2.3 mm | ✓ |
| L1 | 22 µH shielded inductor | 7.3 × 7.3 mm | Inductor_SMD:L_7.3x7.3_H4.5 | 2 pads, 6.4 mm centres | ✓ |
| D1, D2 | SS34, SS14 | SMA (DO-214AC) | Diode_SMD:D_SMA | 2 pads, 4.0 mm centres | ✓ |
| D3–D18 | B5819W | SOD-123 | Diode_SMD:D_SOD-123 | 2 pads, 3.3 mm centres | ✓ |
| C1, C2, C5–C7, C12, C13 | 22 µF / 10 µF ceramic, 22 µF tantalum | 1206 (3216 metric) | Capacitor_SMD:C_1206_3216Metric | 2 pads, 2.95 mm centres | ✓ |
| C4, C8–C11 | 100 nF | 0603 (1608 metric) | Capacitor_SMD:C_0603_1608Metric | 2 pads, 1.55 mm centres | ✓ |
| C3 | 100 µF 16 V electrolytic | SMD can 6.3 × 5.4 mm | Capacitor_SMD:CP_Elec_6.3x5.4 | 2 pads, 5.6 mm centres | ✓ |
| R1–R10 | 0603 resistors | 0603 (1608 metric) | Resistor_SMD:R_0603_1608Metric | 2 pads, 1.65 mm centres | ✓ |
| J1–J5 | JST-PH 2-pin vertical | B2B-PH-K, 2.0 mm pitch | JST_PH_B2B-PH-K_1x02_P2.00mm_Vertical | 2 pads, 2.0 mm, 0.75 mm drill | ✓ |
| J6, J8 / J7 / J9 | Pin headers | 1×4 / 1×2 / 1×3, 2.54 mm | PinHeader_1x0N_P2.54mm_Vertical | 2.54 mm, 1.0 mm drill | ✓ |
| J10 | GY-521 (MPU6050) socket | 1×8, 2.54 mm | PinSocket_1x08_P2.54mm_Vertical | 8 pads, 2.54 mm, 1.0 mm drill | ✓ |
| TP1–TP5 | Test pads VBAT, VM, GND, 3V3, 5V | – | TestPoint_Pad_D1.5mm | 1.5 mm pad | ✓ |
| H1–H4 | M3 mounting holes | 3.2 mm hole | MountingHole_3.2mm_M3 | NPTH | ✓ |

Note: KiCad 10 renamed the L298N footprint in its library, which gives the ERC warning "footprint not found in library". The footprint itself is stored in the PCB file and is unchanged.

## Charger board (TP4056 + DW01A, rev A)

| Ref | Part | Datasheet package | KiCad footprint | From PCB: pads, pitch | Fitted on fabricated board |
|---|---|---|---|---|---|
| U1 | TP4056 | SOP-8 / ESOP-8, 1.27 mm pitch | Package_SO:SOIC-8_3.9x4.9mm_P1.27mm | 8 pads, 1.27 mm (no thermal pad: an ESOP-8 part fits but its pad is not soldered, see Fault Log F-08) | ✓ |
| U2 | DW01A | SOT-23-6, 0.95 mm pitch | Package_TO_SOT_SMD:SOT-23-6 | 6 pads, 0.95 mm | ✓ |
| Q1, Q2 | AO3400A | SOT-23, pins 1–2 1.9 mm apart | Package_TO_SOT_SMD:SOT-23 | 3 pads, 1.9 mm | ✓ |
| J1 | USB-C 6-pin receptacle | Type-C 6P SMD, 4 shell tabs | USB_C_Receptacle_GCT_USB4125-xx-x_6P_TopMnt_Horizontal | 10 pads | ✓ |
| D1, D2 | LED red / green | 0805 | LED_SMD:LED_0805_2012Metric | 2 pads, 1.875 mm centres | ✓ |
| R1, R3–R6, R8 | 0805 resistors | 0805 (2012 metric) | Resistor_SMD:R_0805_2012Metric | 2 pads, 1.825 mm centres | ✓ |
| R7 | 100 Ω | 1206 | Resistor_SMD:R_1206_3216Metric | 2 pads, 2.925 mm centres | ✓ |
| C1–C3 | 10 µF, 100 nF | 0805 | Capacitor_SMD:C_0805_2012Metric | 2 pads, 1.9 mm centres | ✓ |
| TP1–TP6 | Wire pads IN+, IN−, B+, OUT+, B−, OUT− | – | TestPoint_THTPad_D2.0mm_Drill1.0mm | 2.0 mm pad, 1.0 mm drill | ✓ |

