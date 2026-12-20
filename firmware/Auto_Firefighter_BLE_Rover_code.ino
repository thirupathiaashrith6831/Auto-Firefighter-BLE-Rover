// 4-Motor BLE Car + 2 Flame Sensors + Servo Sweep (30..150) + Relay
// Either flame sensor triggers Relay ON & Servo 30..150 sweep;
// Bluetooth manual servo/relay control works when neither sensor detects flame.

#include <SoftwareSerial.h>
#include <Servo.h>

const int BT_RX = 2;
const int BT_TX = 3;
SoftwareSerial btSerial(BT_RX, BT_TX);

// L298N pins (Servo.h safe on Uno)
const int ENA = 5;
const int IN1 = 6;
const int IN2 = 7;
const int IN3 = 8;
const int IN4 = 4;
const int ENB = 11;

// Sensors & actuators
const int FLAME1_PIN = A0;
const int FLAME2_PIN = A1;
const int SERVO_PIN  = 9;
const int RELAY_PIN  = 12;

// Active-LOW defaults for typical IR flame & relay modules
const bool FLAME_ACTIVE_LOW = true;
const bool RELAY_ACTIVE_LOW = true;

Servo nozzleServo;

int carSpeed = 255;
char lastCmd = '\0';
unsigned long lastCmdTime = 0;
const unsigned long STOP_TIMEOUT = 300;

// Servo sweep state
int servoAngle = 90;
int servoDir = 1;
unsigned long lastServoStep = 0;
const unsigned long SERVO_STEP_MS = 20;

// Manual states (used only when neither flame sensor is active)
bool manualServoSweep = false;
bool manualRelayOverride = false;
bool manualRelayState = false;
bool wasFlameActive = false;

void setup() {
  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENB, OUTPUT);

  pinMode(FLAME1_PIN, INPUT);
  pinMode(FLAME2_PIN, INPUT);
  pinMode(RELAY_PIN, OUTPUT);

  stopCar();
  setRelayOutput(false);

  nozzleServo.attach(SERVO_PIN);
  nozzleServo.write(servoAngle);

  Serial.begin(9600);
  btSerial.begin(9600);
  Serial.println("4WD BLE + 2 Flame Sensors + Auto-Sweep + Manual Servo Ready");
}

bool isFlameDetected() {
  int f1 = digitalRead(FLAME1_PIN);
  int f2 = digitalRead(FLAME2_PIN);
  if (FLAME_ACTIVE_LOW) {
    return (f1 == LOW) || (f2 == LOW);
  }
  return (f1 == HIGH) || (f2 == HIGH);
}

void setRelayOutput(bool turnOn) {
  if (RELAY_ACTIVE_LOW) {
    digitalWrite(RELAY_PIN, turnOn ? LOW : HIGH);
  } else {
    digitalWrite(RELAY_PIN, turnOn ? HIGH : LOW);
  }
}

void updateServoSweep() {
  unsigned long now = millis();
  if (now - lastServoStep >= SERVO_STEP_MS) {
    lastServoStep = now;
    servoAngle += servoDir;
    if (servoAngle >= 150) {
      servoAngle = 150;
      servoDir = -1;
    } else if (servoAngle <= 30) {
      servoAngle = 30;
      servoDir = 1;
    }
    nozzleServo.write(servoAngle);
  }
}

void handleFlameAndActuators() {
  bool flame = isFlameDetected();

  if (flame) {
    // Either flame sensor forces Relay ON and continuous 30..150 sweep
    setRelayOutput(true);
    updateServoSweep();

    if (!wasFlameActive) {
      Serial.println("FLAME DETECTED (A0/A1) -> Relay ON, Servo Sweeping");
      wasFlameActive = true;
    }
  } else {
    if (wasFlameActive) {
      Serial.println("Flames cleared -> Returning to Bluetooth/Manual state");
      wasFlameActive = false;
    }

    // Relay: manual override if set, otherwise OFF
    if (manualRelayOverride) {
      setRelayOutput(manualRelayState);
    } else {
      setRelayOutput(false);
    }

    // Servo: manual sweep if enabled via BLE, otherwise stay at 90°
    if (manualServoSweep) {
      updateServoSweep();
    } else if (servoAngle != 90) {
      servoAngle = 90;
      nozzleServo.write(servoAngle);
    }
  }
}

void handleCommand(char cmd) {
  if (cmd == '\n' || cmd == '\r' || cmd == ' ') {
    return;
  }
  cmd = tolower(cmd);

  switch (cmd) {
    case 'f':
    case 'w':
      lastCmdTime = millis();
      if (lastCmd != 'f') {
        moveForward();
        lastCmd = 'f';
        Serial.println("Forward");
      }
      break;

    case 'b':
    case 's':
      lastCmdTime = millis();
      if (lastCmd != 'b') {
        moveBackward();
        lastCmd = 'b';
        Serial.println("Back");
      }
      break;

    case 'l':
    case 'a':
      lastCmdTime = millis();
      if (lastCmd != 'l') {
        turnLeft();
        lastCmd = 'l';
        Serial.println("Left");
      }
      break;

    case 'r':
    case 'd':
      lastCmdTime = millis();
      if (lastCmd != 'r') {
        turnRight();
        lastCmd = 'r';
        Serial.println("Right");
      }
      break;

    case 'x':
    case 'q':
      stopCar();
      Serial.println("Stop");
      break;

    // Manual Relay controls
    case 'm':
      manualRelayOverride = true;
      manualRelayState = true;
      Serial.println("Relay ON (manual)");
      break;

    case 'n':
      manualRelayOverride = true;
      manualRelayState = false;
      Serial.println("Relay OFF (manual)");
      break;

    // Manual Servo controls (active when no flame is detected)
    case 'o':
      manualServoSweep = true;
      Serial.println("Servo Sweep ON (manual)");
      break;

    case 'p':
      manualServoSweep = false;
      servoAngle = 90;
      nozzleServo.write(servoAngle);
      Serial.println("Servo Center 90 (manual)");
      break;

    // Clear manual overrides
    case 'z':
      manualRelayOverride = false;
      manualServoSweep = false;
      Serial.println("Manual overrides cleared");
      break;

    default:
      break;
  }
}

void loop() {
  while (btSerial.available() > 0) {
    handleCommand(btSerial.read());
  }
  while (Serial.available() > 0) {
    handleCommand(Serial.read());
  }

  if (lastCmd != '\0' && (millis() - lastCmdTime >= STOP_TIMEOUT)) {
    stopCar();
    Serial.println("Auto-Stop");
  }

  handleFlameAndActuators();
}

void setLeftMotors(int dir, int spd) {
  if (dir > 0) {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
  } else if (dir < 0) {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
  } else {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
  }
  analogWrite(ENA, constrain(spd, 0, 255));
}

void setRightMotors(int dir, int spd) {
  if (dir > 0) {
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
  } else if (dir < 0) {
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
  } else {
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, LOW);
  }
  analogWrite(ENB, constrain(spd, 0, 255));
}

void moveForward() {
  setLeftMotors(1, carSpeed);
  setRightMotors(1, carSpeed);
}

void moveBackward() {
  setLeftMotors(-1, carSpeed);
  setRightMotors(-1, carSpeed);
}

void turnLeft() {
  setLeftMotors(-1, carSpeed);
  setRightMotors(1, carSpeed);
}

void turnRight() {
  setLeftMotors(1, carSpeed);
  setRightMotors(-1, carSpeed);
}

void stopCar() {
  setLeftMotors(0, 0);
  setRightMotors(0, 0);
  lastCmd = '\0';
}
