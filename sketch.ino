/*
 * Warehouse Robot Control Lab
 * ---------------------------
 * Simulated warehouse line-following robot with obstacle avoidance.
 *
 * Pin Mapping:
 *   - Pin 2  : Left line sensor push switch (INPUT_PULLUP: LOW = line detected)
 *   - Pin 3  : Right line sensor push switch (INPUT_PULLUP: LOW = line
 * detected)
 *   - Pin 5  : Left motor LED (HIGH = motor ON, LOW = motor OFF)
 *   - Pin 6  : Right motor LED (HIGH = motor ON, LOW = motor OFF)
 *   - Pin 9  : HC-SR04 TRIG
 *   - Pin 10 : HC-SR04 ECHO
 */

// -----------------------------------------------------------------------------
// Pin Definitions
// -----------------------------------------------------------------------------
const int LEFT_SENSOR_PIN = 2;
const int RIGHT_SENSOR_PIN = 3;
const int LEFT_MOTOR_PIN = 5;
const int RIGHT_MOTOR_PIN = 6;
const int TRIG_PIN = 9;
const int ECHO_PIN = 10;

// -----------------------------------------------------------------------------
// Control Constants & Thresholds
// -----------------------------------------------------------------------------
const float OBSTACLE_STOP_CM = 15.0;  // Stop immediately at or below 15 cm
const float OBSTACLE_CLEAR_CM = 20.0; // Clear obstacle stop at or above 20 cm

const unsigned long ECHO_TIMEOUT_US = 30000UL; // 30 ms timeout (~514 cm max)
const float MAX_VALID_DISTANCE_CM = 400.0;     // HC-SR04 valid upper limit
const unsigned long LOOP_INTERVAL_MS = 250;    // Serial print & cycle interval

// Robot decision identifiers
const int DECISION_FORWARD = 0;
const int DECISION_LEFT_CORRECTION = 1;
const int DECISION_RIGHT_CORRECTION = 2;
const int DECISION_STOP_LINE_LOSS = 3;
const int DECISION_STOP_OBSTACLE = 4;

// -----------------------------------------------------------------------------
// Global State
// -----------------------------------------------------------------------------
// Hysteresis state variable: remembers whether an obstacle stop is currently
// active.
bool obstacleDetected = false;

// -----------------------------------------------------------------------------
// Helper Functions
// -----------------------------------------------------------------------------

/**
 * Reads a line sensor switch wired with INPUT_PULLUP.
 * Because the switch connects the pin to GND when pressed:
 *   - Raw LOW  -> Switch pressed -> Line detected (returns true / logical HIGH)
 *   - Raw HIGH -> Switch open    -> No line       (returns false / logical LOW)
 */
bool readLineSensor(int pin) {
  int rawState = digitalRead(pin);
  return (rawState == LOW);
}

/**
 * Triggers the HC-SR04 sensor and returns the measured distance in centimeters.
 * Returns -1.0 if the reading times out or falls outside the valid sensor
 * range.
 */
float measureDistanceCm() {
  // Send a clean 10-microsecond trigger pulse
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // Measure echo pulse duration (returns 0 on timeout)
  unsigned long durationUs = pulseIn(ECHO_PIN, HIGH, ECHO_TIMEOUT_US);
  if (durationUs == 0) {
    return -1.0; // Invalid / timeout reading
  }

  // Speed of sound ~0.0343 cm/us, divide by 2 for round-trip distance
  float distanceCm = (durationUs * 0.0343f) / 2.0f;

  if (distanceCm <= 0.0f || distanceCm > MAX_VALID_DISTANCE_CM) {
    return -1.0; // Out of valid HC-SR04 range
  }

  return distanceCm;
}

/**
 * Updates the obstacle hysteresis state based on the latest distance reading.
 * - <= 15 cm : enter obstacle stop (true)
 * - >= 20 cm : clear obstacle stop (false)
 * - 15..20 cm: keep previous state (hysteresis band prevents rapid flickering)
 * - < 0 (invalid): safely keep previous state without triggering false changes
 */
bool updateObstacleState(float distanceCm, bool previousState) {
  if (distanceCm < 0.0f) {
    return previousState;
  }

  if (distanceCm <= OBSTACLE_STOP_CM) {
    return true;
  }

  if (distanceCm >= OBSTACLE_CLEAR_CM) {
    return false;
  }

  // Inside the 15-20 cm hysteresis band: maintain previous state
  return previousState;
}

/**
 * Determines the robot's movement decision.
 * Obstacle detection always takes highest priority over line following.
 */
int decideMovement(bool leftDetected, bool rightDetected, bool obstacleActive) {
  if (obstacleActive) {
    return DECISION_STOP_OBSTACLE;
  }

  if (leftDetected && rightDetected) {
    return DECISION_FORWARD;
  } else if (leftDetected && !rightDetected) {
    // Left sensor sees line, right drifted off -> turn left (right motor
    // drives)
    return DECISION_LEFT_CORRECTION;
  } else if (!leftDetected && rightDetected) {
    // Right sensor sees line, left drifted off -> turn right (left motor
    // drives)
    return DECISION_RIGHT_CORRECTION;
  } else {
    return DECISION_STOP_LINE_LOSS;
  }
}

/**
 * Drives the simulated motor LEDs according to the movement decision.
 */
void controlMotors(int decision, bool &leftMotorOn, bool &rightMotorOn) {
  switch (decision) {
  case DECISION_FORWARD:
    leftMotorOn = true;
    rightMotorOn = true;
    break;

  case DECISION_LEFT_CORRECTION:
    leftMotorOn = false;
    rightMotorOn = true;
    break;

  case DECISION_RIGHT_CORRECTION:
    leftMotorOn = true;
    rightMotorOn = false;
    break;

  case DECISION_STOP_LINE_LOSS:
  case DECISION_STOP_OBSTACLE:
  default:
    leftMotorOn = false;
    rightMotorOn = false;
    break;
  }

  digitalWrite(LEFT_MOTOR_PIN, leftMotorOn ? HIGH : LOW);
  digitalWrite(RIGHT_MOTOR_PIN, rightMotorOn ? HIGH : LOW);
}

/**
 * Converts a decision constant into a readable label for the Serial Monitor.
 */
const char *decisionToText(int decision) {
  switch (decision) {
  case DECISION_FORWARD:
    return "MOVE FORWARD";
  case DECISION_LEFT_CORRECTION:
    return "LEFT CORRECTION";
  case DECISION_RIGHT_CORRECTION:
    return "RIGHT CORRECTION";
  case DECISION_STOP_LINE_LOSS:
    return "STOP (LINE LOSS)";
  case DECISION_STOP_OBSTACLE:
    return "STOP (OBSTACLE)";
  default:
    return "UNKNOWN";
  }
}

/**
 * Prints all sensor states, distance, decision, motor states, and obstacle
 * status.
 */
void printTelemetry(bool leftDetected, bool rightDetected, float distanceCm,
                    int decision, bool leftMotorOn, bool rightMotorOn,
                    bool obstacleActive) {
  Serial.print("Left Sensor: ");
  Serial.print(leftDetected ? "HIGH (Detected)" : "LOW (No Line)");
  Serial.print(" | Right Sensor: ");
  Serial.print(rightDetected ? "HIGH (Detected)" : "LOW (No Line)");
  Serial.print(" | Distance: ");
  if (distanceCm < 0.0f) {
    Serial.print("INVALID");
  } else {
    Serial.print(distanceCm, 1);
    Serial.print(" cm");
  }
  Serial.print(" | Obstacle: ");
  Serial.print(obstacleActive ? "ACTIVE" : "CLEAR");
  Serial.print(" | Decision: ");
  Serial.print(decisionToText(decision));
  Serial.print(" | Left Motor: ");
  Serial.print(leftMotorOn ? "ON" : "OFF");
  Serial.print(" | Right Motor: ");
  Serial.println(rightMotorOn ? "ON" : "OFF");
}

// -----------------------------------------------------------------------------
// Arduino Lifecycle
// -----------------------------------------------------------------------------
void setup() {
  pinMode(LEFT_SENSOR_PIN, INPUT_PULLUP);
  pinMode(RIGHT_SENSOR_PIN, INPUT_PULLUP);

  pinMode(LEFT_MOTOR_PIN, OUTPUT);
  pinMode(RIGHT_MOTOR_PIN, OUTPUT);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  // Ensure motors start safely stopped
  digitalWrite(LEFT_MOTOR_PIN, LOW);
  digitalWrite(RIGHT_MOTOR_PIN, LOW);
  digitalWrite(TRIG_PIN, LOW);

  Serial.begin(9600);
  Serial.println("=== Warehouse Robot Controller Initialized ===");
}

void loop() {
  // 1. Read line sensors (converted from INPUT_PULLUP polarity to logical
  // state)
  bool leftLineDetected = readLineSensor(LEFT_SENSOR_PIN);
  bool rightLineDetected = readLineSensor(RIGHT_SENSOR_PIN);

  // 2. Measure distance and update obstacle hysteresis state
  float distanceCm = measureDistanceCm();
  obstacleDetected = updateObstacleState(distanceCm, obstacleDetected);

  // 3. Decide robot movement (obstacle status always overrides line sensors)
  int decision =
      decideMovement(leftLineDetected, rightLineDetected, obstacleDetected);

  // 4. Control simulated motor LEDs
  bool leftMotorOn = false;
  bool rightMotorOn = false;
  controlMotors(decision, leftMotorOn, rightMotorOn);

  // 5. Report status to Serial Monitor
  printTelemetry(leftLineDetected, rightLineDetected, distanceCm, decision,
                 leftMotorOn, rightMotorOn, obstacleDetected);

  delay(LOOP_INTERVAL_MS);
}
