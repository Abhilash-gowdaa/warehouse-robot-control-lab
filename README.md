# Warehouse Robot Control Lab
## Live Wokwi Simulation

[Click here to run the simulation](https://wokwi.com/projects/482822047627096065)
## Project Overview

This project implements a simulated warehouse line-following robot controller on an **Arduino Uno** using **Arduino C++** and the **Wokwi** electronics simulator.

The robot follows a marked warehouse floor route using two simulated line sensors (push switches), drives two simulated motors (LEDs) with differential steering to correct drift, and monitors the path ahead with an **HC-SR04** ultrasonic distance sensor. Obstacle detection overrides all line-following commands and uses **hysteresis** to ensure safe, flicker-free stopping and resuming.

---

## Hardware & Component List

| Qty | Component | Wokwi Part Type | Purpose |
|---|---|---|---|
| 1 | Arduino Uno | `wokwi-arduino-uno` | Main microcontroller |
| 2 | Push Switches (Blue) | `wokwi-pushbutton` | Simulated Left & Right line sensors |
| 2 | LEDs (Green) | `wokwi-led` | Simulated Left & Right drive motors |
| 2 | 220 Ω Resistors | `wokwi-resistor` | Current-limiting protection for motor LEDs |
| 1 | HC-SR04 Ultrasonic Sensor | `wokwi-hc-sr04` | Front obstacle distance detection |

---

## Pin Mapping

| Component | Signal / Terminal | Arduino Uno Pin | Configuration |
|---|---|---|---|
| Left line sensor switch | `1.l` | **2** | `INPUT_PULLUP` |
| Left line sensor switch | `2.l` | **GND** | Ground reference |
| Right line sensor switch | `1.l` | **3** | `INPUT_PULLUP` |
| Right line sensor switch | `2.l` | **GND** | Ground reference |
| Left motor LED (+ resistor) | Anode (`A`) via `220 Ω` | **5** | `OUTPUT` |
| Left motor LED | Cathode (`C`) | **GND** | Ground reference |
| Right motor LED (+ resistor) | Anode (`A`) via `220 Ω` | **6** | `OUTPUT` |
| Right motor LED | Cathode (`C`) | **GND** | Ground reference |
| HC-SR04 | `VCC` | **5V** | 5V supply |
| HC-SR04 | `GND` | **GND** | Ground reference |
| HC-SR04 | `TRIG` | **9** | `OUTPUT` |
| HC-SR04 | `ECHO` | **10** | `INPUT` |

---

## Circuit Setup

1. **Line Sensor Switches (`D2`, `D3`)**:
   - Each switch connects one terminal to its digital pin (`2` or `3`) and the other terminal to `GND`.
   - Internal pull-up resistors are enabled in software (`pinMode(pin, INPUT_PULLUP)`), eliminating external pull-up resistors.
   - **Polarity note**: Because of `INPUT_PULLUP`, an unpressed switch reads `HIGH` (no line detected), while a pressed switch pulls the pin to `GND` and reads `LOW` (line detected). `readLineSensor()` converts this raw reading into a clean logical boolean (`true` = line detected / logical `HIGH`, `false` = no line / logical `LOW`).
2. **Motor Indicator LEDs (`D5`, `D6`)**:
   - Pin `5` → `220 Ω` resistor → Left LED Anode (`A`); Cathode (`C`) → `GND`.
   - Pin `6` → `220 Ω` resistor → Right LED Anode (`A`); Cathode (`C`) → `GND`.
3. **HC-SR04 Ultrasonic Sensor (`D9`, `D10`)**:
   - `VCC` → `5V`, `GND` → `GND`, `TRIG` → Pin `9`, `ECHO` → Pin `10`.

---

## Project Files

- [sketch.ino](sketch.ino) — Modular Arduino C++ robot controller firmware
- [diagram.json](diagram.json) — Wokwi circuit schematic and wiring
- [libraries.txt](libraries.txt) — Wokwi library manifest (no external libraries required)
- [wokwi.toml](wokwi.toml) — Optional Wokwi CLI / VS Code extension configuration
- [TEST_LOG.md](TEST_LOG.md) — Six verification test cases and debugging example
- [INSTRUCTOR_GUIDE.md](INSTRUCTOR_GUIDE.md) — Concise 15-minute beginner lab teaching guide

---

## How to Run the Simulation

### Option A: Wokwi Web Simulator (Fastest, Zero Installation)

1. Open [https://wokwi.com/projects/new/arduino-uno](https://wokwi.com/projects/new/arduino-uno).
2. Replace the contents of the `sketch.ino` tab with the contents of `sketch.ino` from this folder.
3. Switch to the `diagram.json` tab and replace its contents with `diagram.json` from this folder.
4. Click the green **Start Simulation** button (▶).
5. The Serial Monitor panel opens automatically at the bottom of the screen.

### Option B: VS Code with Wokwi Extension / Arduino CLI

1. Compile `sketch.ino` for Arduino Uno (`arduino:avr:uno`) into `build/`:
   ```bash
   arduino-cli compile --fqbn arduino:avr:uno --output-dir build sketch.ino
   ```
2. Open the folder in VS Code with the **Wokwi Simulator** extension installed (`wokwi.toml` points to `build/sketch.ino.hex` and `build/sketch.ino.elf`), then launch **Wokwi: Start Simulator**.

---

## How to Change Simulated Switch Inputs

- **Hold one button temporarily**: Click and hold either `Left Sensor (D2)` or `Right Sensor (D3)`.
- **Hold both buttons simultaneously (Sticky Mode)**:
  - **Ctrl+Click** (Windows/Linux) or **Cmd+Click** (macOS) a button in Wokwi to latch it pressed; click it again to release.
  - Alternatively, use the configured keyboard shortcuts: press **`1`** for the Left Sensor and **`2`** for the Right Sensor.

---

## How to Change HC-SR04 Distance

1. Start the simulation.
2. Click directly on the **HC-SR04 ultrasonic sensor** (`ultrasonic`) in the Wokwi canvas.
3. A **Distance slider** (`2 cm` to `400 cm`) appears above the sensor. Drag the slider to test distances such as `10 cm`, `17 cm`, `25 cm`, and `100 cm`.

---

## Serial Monitor Instructions

- Baud rate: **`9600`**
- The controller prints a continuous status line every `250 ms` showing:
  - Left sensor logical state (`HIGH (Detected)` / `LOW (No Line)`)
  - Right sensor logical state (`HIGH (Detected)` / `LOW (No Line)`)
  - Measured ultrasonic distance in `cm` (or `INVALID` on echo timeout)
  - Obstacle detection status (`ACTIVE` / `CLEAR`)
  - Current robot decision (`MOVE FORWARD`, `LEFT CORRECTION`, `RIGHT CORRECTION`, `STOP (LINE LOSS)`, `STOP (OBSTACLE)`)
  - Left motor LED state (`ON` / `OFF`)
  - Right motor LED state (`ON` / `OFF`)

Example output:
```text
Left Sensor: HIGH (Detected) | Right Sensor: HIGH (Detected) | Distance: 100.0 cm | Obstacle: CLEAR | Decision: MOVE FORWARD | Left Motor: ON | Right Motor: ON
```

---

## Robot Decision Logic

### Priority Rule

**Obstacle detection always overrides line-following logic.** If `obstacleDetected == true`, both motors are forced `OFF` regardless of line sensor states.

### Line-Following Truth Table (When `Obstacle == CLEAR`)

| Left Sensor | Right Sensor | Robot Decision | Left Motor LED | Right Motor LED | Physical Steering Effect |
|---|---|---|---|---|---|
| `HIGH` (detected) | `HIGH` (detected) | Move forward | **ON** | **ON** | Robot drives straight along the route |
| `HIGH` (detected) | `LOW` (no line) | Left correction | **OFF** | **ON** | Right wheel drives forward to pivot robot left back onto the line |
| `LOW` (no line) | `HIGH` (detected) | Right correction | **ON** | **OFF** | Left wheel drives forward to pivot robot right back onto the line |
| `LOW` (no line) | `LOW` (no line) | Stop | **OFF** | **OFF** | Line lost — safe stop |

---

## Obstacle Hysteresis Explanation

Rather than using a single cutoff threshold (e.g., `distance <= 15`), the controller maintains a Boolean state variable `obstacleDetected` with two thresholds:

- **`distance <= 15.0 cm`**: `obstacleDetected` becomes **`true`** → immediate obstacle stop (both motors `OFF`).
- **`distance >= 20.0 cm`**: `obstacleDetected` becomes **`false`** → obstacle cleared, robot resumes line-following.
- **`15.0 cm < distance < 20.0 cm`** (deadband / hysteresis zone): `obstacleDetected` **keeps its previous state**.
  - If the robot was already stopped (`true`), it stays stopped until the obstacle clears to at least `20 cm`.
  - If the robot was moving (`false`), it keeps following the line until an obstacle gets within `15 cm`.

**Why this matters:** Real ultrasonic sensors have small measurement jitter (±1–2 cm). Without hysteresis, an obstacle hovering near `15 cm` would cause the motors to rapidly flicker ON and OFF. Hysteresis creates a `5 cm` buffer zone that keeps motor behavior smooth and safe.

**Invalid reading safety:** If `pulseIn()` times out (`0 µs`) or returns a value outside the HC-SR04 range (`<= 0 cm` or `> 400 cm`), `measureDistanceCm()` returns `-1.0`. The controller ignores invalid readings instead of treating `0` as `0 cm <= 15 cm`, preventing phantom stops.
