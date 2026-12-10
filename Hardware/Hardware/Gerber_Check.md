# Gerber and Drill Check

The Gerber/drill sets in `*/Fabrication/` are the files that were used to make the boards:

| Board | File | Made with | Date |
|---|---|---|---|
| Main board v2.1 | `Main_Board/Fabrication/Gerber_N20_robot_v2.1.zip` (9 layers + PTH/NPTH drill + job file) | KiCad 7.0 | 3 Nov 2026 |
| Charger rev A | `TP4056_Charger/Fabrication/gerber_TP4056_charger_35x25.zip` (5 layers, 1-layer copper + drill + job file) | KiCad 7.0 | 10 Nov 2026 |

The KiCad files were edited after that for the ERC/DRC check (PWR_FLAGs, charger schematic, no-connect nets; Fault Log F-02). To confirm the fabricated boards still match the final KiCad files, the Gerbers and drill files were exported again from the final files with KiCad 10.0.8 on 10 Dec 2026 and compared feature by feature with the fabricated set.

| Layer | Main board | Charger |
|---|---|---|
| Copper pads and tracks (F.Cu, B.Cu) | Identical: 394 + 295 pads, 295 + 21 track segments | Identical: 60 pads, 105 track segments |
| Drill holes and slots | Identical: 299 holes (0.3, 0.4, 0.75, 1.0, 3.2 mm) | Identical: 6 holes 1.0 mm + 4 USB-C slots 0.6 mm (KiCad 10 writes slots as routed paths instead of G85) |
| Solder mask, paste | Identical | Identical |
| Board outline | Identical (same arcs, opposite direction notation) | Identical |
| Silkscreen | Identical artwork; KiCad 7 also clipped silk over pads | Same |
| Copper zone fill | 0.2 % area difference on F.Cu (thin slivers; four islands under 0.13 mm² not refilled), 0.08 % on B.Cu | Zone now joins fully around the four USB-C shell pads (about 0.4 mm² each); everything else the same |

Result: the fabricated boards match the final design. The only differences are zone-fill details from refilling with a newer KiCad version, which do not change any connection.

Fabrication plots (PDF, 1:1 on A4, one page per layer with the board outline): `Main_Board/Fabrication/robot_fabrication_plots_1to1.pdf`, `TP4056_Charger/Fabrication/tp4056_fabrication_plots_1to1.pdf`. They print at true size when printed at 100 %.
