# 03 Full-System Integration and Acceptance Test

Run after all subsystem tests in [02_Subsystem_Tests](02_Subsystem_Tests.md) pass. Copy each result into [Acceptance Criteria](../Documentation/Acceptance_Criteria.md).

Firmware build tag: ______________ Floor surface: ______________

| Step | Procedure | Acceptance ID | Result | Pass? |
|---|---|---|---|---|
| 1 | Full charge, record time | AC-05, AC-07 | | |
| 2 | Wander on the floor 10 min; note any reset and the reason on the boot screen | AC-09 | | |
| 3 | During step 2, single-tap 10 times (happy wiggle, heaviest motor load) | AC-09, AC-12 | | |
| 4 | Measure VM and 5V while wandering | AC-01, AC-02, AC-04 | | |
| 5 | Measure L298N, AMS1117 temperature at the end of step 2 | AC-08 | | |
| 6 | Table-edge test (hand under the robot) 5 times | AC-10 | | |
| 7 | ROTATE turn angle on the floor | AC-11 | | |
| 8 | Lift and shake while wandering, 5 times | AC-13 | | |
| 9 | Repeat steps 2–3 at battery ≈ 3.6 V | AC-09 | | |
| 10 | Keep wandering until low battery, record runtime | AC-15 | | |

Waveforms and photos taken during this test go in `Testing/Measurements/` with the step number in the file name (for example `step4_VM_wandering.png`).

Tested by: ____________ Witness: ____________ Date: ________
