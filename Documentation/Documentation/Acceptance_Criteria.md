# Acceptance Criteria

The robot is accepted when every criterion below passes. Results are from the functional test on 10 Dec 2026 ([Test Results](../Testing/Test_Results.md)).

| ID | Criterion | Target | Result |
|---|---|---|---|
| AC-01 | Power-up | Robot starts from the battery and shows the boot screen | Pass |
| AC-02 | Charging | Charges over USB-C and stops at 4.2 V ± 1 % (4.16–4.24 V) | Pass (about 4.17 V) |
| AC-03 | No resets while driving | No resets while wandering on the floor | Pass (battery 3.9 V, after fix F-03) |
| AC-04 | Movement | All four wheels drive forward, backward, rotate and circle | Pass |
| AC-05 | Touch gestures | Single, double, triple tap and 4 s hold each do their action | Pass |
| AC-06 | Motion reactions | Shake → DIZZY; tilt while wandering → SCARED and backs away | Pass |
| AC-07 | Display pages | Face, clock and weather pages all show | Pass |
| AC-08 | Wi-Fi | Connects and updates time and weather | Pass |
