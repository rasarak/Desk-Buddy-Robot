# System Block Diagram

![System block diagram](Block_Diagram.png)

Source: [`Block_Diagram.dot`](Block_Diagram.dot) (Graphviz: `dot -Tpng -Gdpi=170 Block_Diagram.dot -o Block_Diagram.png`).

- Orange arrows are power, blue arrows are signals.
- Power path: battery → charger board protection (DW01A) → J6 → power switch J7 → VBAT → MT3608 boost (VM 7.0 V) → L298N motor supply, and VM → AMS1117 → 5 V for the XIAO (through D2) and the L298N logic. The XIAO's 3.3 V output supplies the OLED, MPU6050 and TTP223.
- Test points on the main board: TP1 VBAT, TP2 VM, TP3 GND, TP4 3V3, TP5 5V.
- Pin numbers match firmware v2.1 turnfix2 (`Firmware/`).
