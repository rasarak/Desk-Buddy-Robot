# Fault Log

Every problem found during design checks, assembly and testing, with its cause, fix and how the fix was checked. Firmware versions are listed in the [firmware changelog](../Firmware/CHANGELOG.md).

| ID | Date | Area | Problem | Status |
|---|---|---|---|---|
| F-01 | 22 Nov 2026 | Charger board | Board did not charge the battery | Closed |
| F-02 | 9 Dec 2026 | Both boards (design) | ERC errors, and charger had no schematic file | Closed |
| F-03 | 10 Dec 2026 | Power / motors | XIAO reset when the robot backed up and then turned on the floor | Closed |
| F-04 | 10 Dec 2026 | Motion firmware | Robot barely turned; wheels slipped | Closed |
| F-05 | 10 Dec 2026 | Motion firmware | Lifting and shaking the robot while wandering did not make it dizzy | Closed |
| F-06 | 10 Dec 2026 | Motion firmware | DIZZY face by itself after driving forward and stopping | Closed |
| F-07 | 10 Dec 2026 | Main board (design) | Battery current at motor start is above the L1 rating | Open (next PCB revision) |
| F-08 | 9 Dec 2026 | Charger board (design) | TP4056 footprint has no thermal pad; USB-C A9/B12 not connected | Open (next PCB revision) |

---

## F-01 Charger board did not charge

- **Symptom:** With USB-C connected, the battery was not charged.
- **Cause:** The TP4056 IC was faulty.
- **Fix:** Replaced the TP4056 IC.
- **Check:** After the repair the charger charges and regulates B+ at about 4.17 V (target 4.2 V ±1 %).

## F-02 ERC errors and missing charger schematic

- **Symptom:** First ERC run on the main board: 3 errors, "power input pin not driven", on GND, VBAT and VM. The charger project had a PCB but no schematic file.
- **Cause:** GND, VBAT and VM are driven by the battery and the MT3608, which KiCad cannot see as power outputs. The charger PCB had been laid out without a schematic.
- **Fix:** Added a PWR_FLAG to GND, VBAT and VM. Drew the charger schematic from the PCB and checked every pin, then updated the PCB from the schematic.
- **Check:** ERC 0 errors on both boards, DRC 0 errors, schematic/PCB parity 0. See [ERC/DRC results](../Hardware/ERC_DRC_Results.pdf).

## F-03 XIAO reset when reversing and turning on the floor

- **Symptom:** Battery 3.9 V (3000 mAh). On the floor the robot reset when it backed up and then started a turn. With the robot lifted (wheels free) it did not reset.
- **Cause:** A motor that is still turning backwards when it is driven forwards draws up to about 2× its stall current. The MT3608 boost (3.7 V → 7 V) roughly doubles that again at the battery. The SPICE simulation shows a battery peak of 3.65 A and VBAT down to 3.16 V for a motor step of only 0.3 A → 0.9 A ([SPICE results](../Simulation/SPICE_Results.pdf)). This is above the DW01A over-current limit (about 2.5 A: 150 mV across the two AO3400A switches) and the L1 rating (3 A). The v2.1 turns-2 firmware braked only 40 ms before reversing, and did not brake at all when a stop was followed straight away by a move in the other direction.
- **Fix:** Firmware v2.1 softstart: 200 ms brake before any wheel is driven again (also after a stop), 250 ms PWM ramp. The OLED shows the last reset reason at boot, to tell brownout (BROWNOUT) from a full power cut (POWER ON).
- **Check:** On the floor at 3.9 V the robot no longer reset. A firmware simulation of 5 × 20 min of random driving gave 0 wheel reversals with less than 200 ms of braking (old firmware: about 6,250).
- **Recommended:** repeat the floor test at about 3.6 V battery (worst case).

## F-04 Robot barely turned

- **Symptom:** During ROTATE the wheels slipped and the robot turned only a little.
- **Cause:** ROTATE was an arc turn (all four wheels forward, one side slower). On a 4-wheel skid-steer robot the slow side pushes against the turn, so the turning force is small. The first softstart build also lowered the turn duty (outer 200, inner 120), which made it worse.
- **Fix:** Firmware v2.1 turnfix: turn duty back to 255 / 140 / 190, and ROTATE now spins on the spot (one side forward, the other backward). Spinning uses all four wheels to turn the robot for about the same battery current.
- **Check:** Firmware simulation: brake and ramp timing unchanged (0 reversals under 200 ms). Functional test on the floor: works ([Test Results](../Testing/Test_Results.md)).

## F-05 No DIZZY when lifted and shaken

- **Symptom:** While wandering, picking the robot up and shaking it did not make it dizzy.
- **Cause:** Lifting tilts the robot, which starts SCARED, and SCARED blocked the shake detection. With the wheels turning, the shake threshold is also 2.5× higher (25 instead of 10).
- **Fix:** Firmware v2.1 turnfix: a shake can end SCARED and start DIZZY, and while the robot is tilted or scared the normal threshold is used.
- **Check:** Firmware simulation: lifted and shaken → DIZZY after about 0.9 s (old firmware: no DIZZY). Functional test: works.

## F-06 DIZZY by itself after a stop

- **Symptom:** With v2.1 turnfix the robot sometimes showed the DIZZY face by itself after driving forward and stopping.
- **Cause:** During the 0.45 s motor brake/ramp the MPU6050 was not read. The MPU6050_tockn library then multiplies one gyro reading by the whole 0.45 s gap, so a little wheel judder looks like a big tilt. The robot then counted as "lifted", the lower shake threshold was used, and the wheel judder was enough for DIZZY. The same effect also caused some false SCARED reactions in older versions.
- **Fix:** Firmware v2.1 turnfix2: the tilt used for edge and pick-up detection has its own filter that holds the last angle across a pause, and the MPU6050 keeps updating during motor waits.
- **Check:** Firmware simulation of 20 min on the floor with wheel judder: 0 false DIZZY and 0 false SCARED (v2.1 turnfix: about 110 each). Table-edge detection still reacts in 0.55 s, the same as before. Functional test: works.

## F-07 Battery current at motor start above the L1 rating (design)

- **Finding:** SPICE shows a 3.65 A peak in L1 at motor start; L1 is rated 3 A.
- **Action now:** Soft start in firmware (F-03).
- **Next PCB revision:** Use a 22 µH inductor with Isat ≥ 4 A and add 470–1000 µF bulk capacitance on VM near the L298N drivers.

## F-08 Charger board design issues (design)

- **Finding:** The U1 footprint (SOIC-8) has no thermal pad, so the TP4056 runs hotter while charging. USB-C pins A9 (VBUS) and B12 (GND) are not connected; the board still charges with the plug either way round.
- **Next PCB revision:** ESOP-8 footprint with thermal pad and vias; connect A9 and B12.
