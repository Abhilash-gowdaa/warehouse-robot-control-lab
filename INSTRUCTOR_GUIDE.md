# Instructor Guide: Warehouse Robot Control Lab (15-Minute Activity)

## Learning Objective

Students will understand how a microcontroller converts **digital and distance sensor inputs** into **safe motor control outputs**, including why **safety overrides** (obstacle stops) and **hysteresis** are essential in real-world robotics.

---

## Required Setup (2 Minutes)

- **Environment:** Browser with [Wokwi Arduino Uno Simulator](https://wokwi.com/projects/new/arduino-uno) (or VS Code with Wokwi extension).
- **Files:** Load `sketch.ino` and `diagram.json` from this project folder.
- **Controls to point out to students:**
  - **Green Start button (▶)** to run the simulation and open the **Serial Monitor**.
  - **Left & Right Sensor buttons** (`D2`, `D3`): **Ctrl+Click** (Windows/Linux) or **Cmd+Click** (macOS) to lock a button down (simulating a sensor over the floor line).
  - **HC-SR04 sensor**: Click it while running to drag the **distance slider**.

---

## How Sensor Readings Become Motor Commands (3 Minutes)

Every `250 ms`, the Arduino runs a 4-step control loop:

1. **Read Line Sensors (`D2`, `D3`):** Because the switches use `INPUT_PULLUP`, pressing a switch pulls the pin `LOW` (`0 V`). The code converts `LOW` into `true` ("line detected").
2. **Measure Distance (`D9`, `D10`):** The HC-SR04 sends a `10 µs` sound pulse and times how long the echo takes to return.
3. **Decide Movement (Safety First!):**
   - **First check:** Is an obstacle active (`<= 15 cm`, or still `< 20 cm` after stopping)? If **yes**, stop both motors immediately—ignore the line sensors.
   - **Second check:** If the path is clear, use the two line sensors to drive straight (both LEDs ON), steer left (Right LED ON), steer right (Left LED ON), or stop on line loss (both LEDs OFF).
4. **Update Motor LEDs (`D5`, `D6`) & Serial Monitor:** Turn LEDs ON/OFF and print the full status line.

---

## Prediction Question (2 Minutes)

Ask the class before they test it in Wokwi:

> **Question:** *What happens when both line sensors detect the line (indicating "Move Forward"), but the HC-SR04 detects an obstacle at `10 cm`?*

*(Have students vote: A) Move forward, B) Turn left, or C) Stop both motors.)*

---

## Hands-On Simulation Activity (6 Minutes)

Have students start the simulation and test the following in order:

1. **Line Loss:** Leave both buttons unpressed (`distance = 100 cm`). Observe both LEDs and Serial Monitor.
2. **Forward Movement:** `Ctrl+Click` (or `Cmd+Click`) **both** Left and Right buttons. Verify both LEDs light up.
3. **Drift Correction:** Unlatch the Right button while keeping Left latched. Notice which motor LED stays ON to steer back left, then reverse it (only Right latched).
4. **Obstacle Override:** Keep **both** line buttons latched, click the HC-SR04, and slide distance down to **`10 cm`**. Observe the LEDs and Serial Monitor.
5. **Hysteresis Test:** Slowly drag the slider from `10 cm` to **`17 cm`** (stays stopped!), then to **`25 cm`** (resumes moving forward!).

---

## Answer Key (2 Minutes)

- **Prediction Question Answer:** **C — Both motors stop immediately (`STOP (OBSTACLE)`).** Safety logic has strict priority over line-following navigation.
- **Line-Following Outputs:**
  - Both pressed → Left Motor **ON**, Right Motor **ON** (`MOVE FORWARD`)
  - Only Left pressed → Left Motor **OFF**, Right Motor **ON** (`LEFT CORRECTION`)
  - Only Right pressed → Left Motor **ON**, Right Motor **OFF** (`RIGHT CORRECTION`)
  - Neither pressed → Left Motor **OFF**, Right Motor **OFF** (`STOP (LINE LOSS)`)
- **Hysteresis Test (`17 cm`):** Both motors stay **OFF** (`Obstacle: ACTIVE`) until distance reaches `>= 20 cm`.

---

## Why 15 cm and 20 cm Thresholds Are Used

If a robot used a single threshold (for example, stop at `<= 15 cm` and resume at `> 15 cm`), small sensor noise (like `14.8 cm` → `15.2 cm` → `14.9 cm`) would cause the motors to **rapidly stutter ON and OFF** ("chattering"). Using **15 cm to stop** and **20 cm to resume** creates a **5 cm hysteresis buffer**: once stopped, the robot stays safely halted until the obstacle genuinely moves away to at least `20 cm`.
