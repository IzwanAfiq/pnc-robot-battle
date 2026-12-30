/*
  MDDRC5 - RC mixed mode + PNC Robot Battle game controller

  RC1: steering
  RC2: throttle

  Based on the "MDDRC5 - Simple RC mixed-mode example" (same pins, same mixing).
  It does two jobs:

  1. On the robot: drives the two motors from the RC receiver, as before.
  2. On a computer: when the game connects over USB, the motors stop and the
     board sends the stick positions to the game, about 50 times a second:
         CH1:1500 | CH2:1500        (CH1 = steering, CH2 = throttle, 0 = no signal)
     The motors stay off until the board is restarted.

  In the game: Controls > GAGOH / MDDRC (USB) > Connect board. Use Chrome or Edge.

  Software: Arduino IDE, "Raspberry Pi Pico/RP2040" boards by Earle Philhower
  Board: Raspberry Pi Pico
*/

// ---------------- User settings ----------------

// true:  RC1 = throttle, RC2 = steering
// false: RC1 = steering, RC2 = throttle
const bool RC1_IS_THROTTLE = false;

// Motor alignment (0 to 255). Reduce the faster motor as required.
const uint8_t MAX_LEFT_FORWARD = 255;
const uint8_t MAX_LEFT_REVERSE = 255;
const uint8_t MAX_RIGHT_FORWARD = 255;
const uint8_t MAX_RIGHT_REVERSE = 255;

const uint16_t RC_CENTER_US = 1500;
const uint16_t RC_MIN_US = 1000;
const uint16_t RC_MAX_US = 2000;
const uint16_t RC_DEADBAND_US = 35;

// ---------------- MDDRC5 pins ----------------

const uint8_t RC1_PIN = 1;
const uint8_t RC2_PIN = 0;

const uint8_t M1_DIR_PIN = 10;
const uint8_t M1_PWM_PIN = 11;
const uint8_t M1_SLEEP_PIN = 12;

const uint8_t M2_DIR_PIN = 21;
const uint8_t M2_PWM_PIN = 20;
const uint8_t M2_SLEEP_PIN = 18;

const uint32_t RC_LOST_US = 100000;     // no pulse for 0.1 s means no signal
const uint16_t RC_VALID_MIN_US = 950;
const uint16_t RC_VALID_MAX_US = 2050;

// ---------------- RC input ----------------

// Pulses are timed in the background, so both channels stay fresh.
struct Channel {
  volatile uint32_t start;
  volatile uint32_t width;
  volatile uint32_t seen;
};
Channel rc1, rc2;

void onEdge(uint8_t pin, Channel &c)
{
  uint32_t now = micros();
  // The MDDRC5 RC input circuitry produces active-LOW pulses.
  if (digitalRead(pin) == LOW) {
    c.start = now;
  } else {
    uint32_t width = now - c.start;
    if (width >= RC_VALID_MIN_US && width <= RC_VALID_MAX_US) {
      c.width = width;
      c.seen = now;
    }
  }
}
void onRc1() { onEdge(RC1_PIN, rc1); }
void onRc2() { onEdge(RC2_PIN, rc2); }

// Pulse length in microseconds, or 0 when there is no signal.
uint16_t readPulse(Channel &c)
{
  noInterrupts();
  uint32_t width = c.width;
  uint32_t age = micros() - c.seen;
  if (age > RC_LOST_US) c.width = 0;
  interrupts();
  return age > RC_LOST_US ? 0 : width;
}

// ---------------- Motors ----------------

// Convert an RC pulse to -255..255.
int16_t pulseToCommand(uint16_t pulseUs)
{
  int32_t offset = (int32_t)pulseUs - RC_CENTER_US;

  if (abs(offset) <= RC_DEADBAND_US) {
    return 0;
  }
  if (offset > 0) {
    return constrain(map(pulseUs, RC_CENTER_US, RC_MAX_US, 0, 255), 0, 255);
  }
  return constrain(map(pulseUs, RC_MIN_US, RC_CENTER_US, -255, 0), -255, 0);
}

int16_t applyMotorLimit(int16_t command, uint8_t maxForward, uint8_t maxReverse)
{
  if (command > 0) {
    return (int32_t)command * maxForward / 255;
  }
  return (int32_t)command * maxReverse / 255;
}

void setMotor(uint8_t dirPin, uint8_t pwmPin, int16_t command)
{
  command = constrain(command, -255, 255);

  // MDDRC5 motor-driver polarity: HIGH is physical forward.
  digitalWrite(dirPin, command > 0 ? HIGH : LOW);
  analogWrite(pwmPin, abs(command));
}

void stopMotors()
{
  analogWrite(M1_PWM_PIN, 0);
  analogWrite(M2_PWM_PIN, 0);
}

// ---------------- Main program ----------------

bool gameMode = false;   // becomes true once a computer opens the USB port

void setup()
{
  pinMode(RC1_PIN, INPUT_PULLUP);
  pinMode(RC2_PIN, INPUT_PULLUP);

  pinMode(M1_DIR_PIN, OUTPUT);
  pinMode(M1_PWM_PIN, OUTPUT);
  pinMode(M1_SLEEP_PIN, OUTPUT);
  pinMode(M2_DIR_PIN, OUTPUT);
  pinMode(M2_PWM_PIN, OUTPUT);
  pinMode(M2_SLEEP_PIN, OUTPUT);

  analogWriteFreq(20000);
  stopMotors();

  // Wake both motor drivers.
  digitalWrite(M1_SLEEP_PIN, HIGH);
  digitalWrite(M2_SLEEP_PIN, HIGH);

  attachInterrupt(digitalPinToInterrupt(RC1_PIN), onRc1, CHANGE);
  attachInterrupt(digitalPinToInterrupt(RC2_PIN), onRc2, CHANGE);

  Serial.begin(115200);
}

void loop()
{
  uint16_t rc1Pulse = readPulse(rc1);
  uint16_t rc2Pulse = readPulse(rc2);

  uint16_t throttlePulse = RC1_IS_THROTTLE ? rc1Pulse : rc2Pulse;
  uint16_t steeringPulse = RC1_IS_THROTTLE ? rc2Pulse : rc1Pulse;

  if (!gameMode && Serial) {
    gameMode = true;
    stopMotors();
    digitalWrite(M1_SLEEP_PIN, LOW);
    digitalWrite(M2_SLEEP_PIN, LOW);
  }

  if (gameMode) {
    if (Serial) {
      Serial.printf("CH1:%u | CH2:%u\r\n", steeringPulse, throttlePulse);
    }
    delay(20);
    return;
  }

  // Stop when either RC channel is missing.
  if (throttlePulse == 0 || steeringPulse == 0) {
    stopMotors();
    return;
  }

  int16_t throttle = pulseToCommand(throttlePulse);
  int16_t steering = pulseToCommand(steeringPulse);

  // Differential-drive mixing.
  int16_t leftCommand = constrain(throttle + steering, -255, 255);
  int16_t rightCommand = constrain(throttle - steering, -255, 255);

  leftCommand = applyMotorLimit(leftCommand, MAX_LEFT_FORWARD, MAX_LEFT_REVERSE);
  rightCommand = applyMotorLimit(rightCommand, MAX_RIGHT_FORWARD, MAX_RIGHT_REVERSE);

  setMotor(M1_DIR_PIN, M1_PWM_PIN, leftCommand);
  setMotor(M2_DIR_PIN, M2_PWM_PIN, rightCommand);
}
