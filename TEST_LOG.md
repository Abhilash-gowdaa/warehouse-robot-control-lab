# Test Log: Warehouse Robot Control Lab

## Verification Status Summary

| Verification Type | Status | Notes |
|---|---|---|
| Circuit JSON & Pin Mapping Validation | **Passed (Automated)** | Verified `diagram.json` parses cleanly (8 parts, 14 connections) and all Wokwi part IDs and pin names (`2`, `3`, `5`, `6`, `9`, `10`, `5V`, `GND.1`–`GND.3`, `VCC`, `TRIG`, `ECHO`, `1.l`, `2.l`, `A`, `C`, `1`, `2`) match official Wokwi component specifications. |
| Arduino C++ Compilation Check | **Pending Manual Execution** | `arduino-cli`, `wokwi-cli`, `pio`, and `avr-g++` are not installed in this environment. Code was verified by static review against Arduino Uno core APIs (`pinMode`, `digitalRead`, `digitalWrite`, `pulseIn`, `delayMicroseconds`, `Serial`). |
| Live Wokwi Simulation (6 Test Cases) | **Pending Manual Execution** | Chrome remote debugging (`chrome_devtools`) was unavailable in this environment, so live Wokwi simulation runs were not executed here. Execute the 6 cases below in Wokwi and record the observed outputs in the **Actual Result** and **Pass/Fail** columns. |

---

## Functional Test Cases

> **Precondition:** Load `sketch.ino` and `diagram.json` in [Wokwi Arduino Uno Simulator](https://wokwi.com/projects/new/arduino-uno), click **Start Simulation**, and open the Serial Monitor (`9600` baud). Use **Ctrl+Click** (Windows/Linux) or **Cmd+Click** (macOS) to latch/unlatch push switches, and click the HC-SR04 part to adjust the distance slider.

| Test ID | Test Case | Input Conditions | Expected Result | Actual Result | Pass/Fail |
|---|---|---|---|---|---|
| **TC-01** | **Forward movement** | Left Sensor (`D2`): Pressed (`HIGH (Detected)`)<br>Right Sensor (`D3`): Pressed (`HIGH (Detected)`)<br>HC-SR04 Distance: `100 cm` (no obstacle) | `Obstacle: CLEAR`<br>`Decision: MOVE FORWARD`<br>Left Motor LED (`D5`): **ON**<br>Right Motor LED (`D6`): **ON** | *Pending manual Wokwi execution* | Pending |
| **TC-02** | **Left correction** | Left Sensor (`D2`): Pressed (`HIGH (Detected)`)<br>Right Sensor (`D3`): Released (`LOW (No Line)`)<br>HC-SR04 Distance: `100 cm` (no obstacle) | `Obstacle: CLEAR`<br>`Decision: LEFT CORRECTION`<br>Left Motor LED (`D5`): **OFF**<br>Right Motor LED (`D6`): **ON** | *Pending manual Wokwi execution* | Pending |
| **TC-03** | **Right correction** | Left Sensor (`D2`): Released (`LOW (No Line)`)<br>Right Sensor (`D3`): Pressed (`HIGH (Detected)`)<br>HC-SR04 Distance: `100 cm` (no obstacle) | `Obstacle: CLEAR`<br>`Decision: RIGHT CORRECTION`<br>Left Motor LED (`D5`): **ON**<br>Right Motor LED (`D6`): **OFF** | *Pending manual Wokwi execution* | Pending |
| **TC-04** | **Line loss** | Left Sensor (`D2`): Released (`LOW (No Line)`)<br>Right Sensor (`D3`): Released (`LOW (No Line)`)<br>HC-SR04 Distance: `100 cm` (no obstacle) | `Obstacle: CLEAR`<br>`Decision: STOP (LINE LOSS)`<br>Left Motor LED (`D5`): **OFF**<br>Right Motor LED (`D6`): **OFF** | *Pending manual Wokwi execution* | Pending |
| **TC-05** | **Obstacle stop** | Left Sensor (`D2`): Pressed (`HIGH (Detected)`)<br>Right Sensor (`D3`): Pressed (`HIGH (Detected)`)<br>HC-SR04 Distance: `10 cm` (`<= 15 cm`) | `Obstacle: ACTIVE`<br>`Decision: STOP (OBSTACLE)`<br>Left Motor LED (`D5`): **OFF**<br>Right Motor LED (`D6`): **OFF** | *Pending manual Wokwi execution* | Pending |
| **TC-06** | **Resume movement** | Immediately after **TC-05** (`Obstacle: ACTIVE`), keep both sensors pressed (`HIGH (Detected)`) and increase HC-SR04 Distance to `25 cm` (`>= 20 cm`) | `Obstacle: CLEAR`<br>`Decision: MOVE FORWARD`<br>Left Motor LED (`D5`): **ON**<br>Right Motor LED (`D6`): **ON** | *Pending manual Wokwi execution* | Pending |

*(Optional Hysteresis Check between TC-05 and TC-06: After TC-05 stops the robot at `10 cm`, set HC-SR04 to `17 cm` before going to `25 cm`. Expected: `Obstacle: ACTIVE`, `Decision: STOP (OBSTACLE)`, both motor LEDs remain **OFF** until distance reaches `>= 20 cm`.)*

---

## Debugging Example

### Bug: Phantom Obstacle Stops When HC-SR04 Echo Times Out

- **Symptom:** When the ultrasonic echo pulse timed out (for example, no echo returned within `30 ms` or a loose `ECHO` wire), the robot immediately entered `STOP (OBSTACLE)` and refused to move even when the path ahead was completely clear.
- **Root Cause:** Arduino's `pulseIn(ECHO_PIN, HIGH, ECHO_TIMEOUT_US)` returns `0` when a timeout occurs. In the naive formula:
  ```cpp
  unsigned long durationUs = pulseIn(ECHO_PIN, HIGH, 30000UL);
  float distanceCm = (durationUs * 0.0343f) / 2.0f; // 0 * 0.0343 / 2 = 0.0 cm!
  ```
  a timeout produced `0.0 cm`. Because `0.0 <= 15.0`, `updateObstacleState()` treated a missed/timed-out echo as an obstacle touching the front of the robot (`0 cm`) and latched `obstacleDetected = true`.
- **Fix Applied in `sketch.ino`:**
  1. `measureDistanceCm()` explicitly checks `if (durationUs == 0)` and `if (distanceCm <= 0.0f || distanceCm > 400.0f)`, returning `-1.0` as an invalid-reading sentinel.
  2. `updateObstacleState()` checks `if (distanceCm < 0.0f) return previousState;`, safely preserving the prior hysteresis state instead of misinterpreting a sensor timeout as `0 cm`.
  3. `printTelemetry()` prints `Distance: INVALID` in the Serial Monitor so the operator can immediately diagnose wiring or out-of-range conditions.
