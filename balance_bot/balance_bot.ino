// Jayam Srivastava

#include <Wire.h>

const byte ENC_LA = 2;
const byte ENC_RA = 3;
const byte BIN1 = 4;
const byte BIN2 = 5;
const byte STBY = 6;
const byte AIN1 = 7;
const byte AIN2 = 8;
const byte PWMA = 9;
const byte PWMB = 10;
const byte ENC_LB = 11;
const byte ENC_RB = 12;
const byte LED = 13;

const byte MPU = 0x68;
const float GYRO_SCALE = 65.5;

// tilt_test reading at the balance point
const float BALANCE_ANGLE = 0.0;
const float START_ANGLE = 3.0;
const float FALL_ANGLE = 40.0;

const float KP = 55.0;
const float KI = 80.0;
const float KD = 3.0;
const float I_MAX = 1.5;

const float KV = 0.34;
const float KX = 0.21;
const float KT = 0.3;
const float MAX_LEAN = 12.0;
const float MAX_TURN = 30.0;

const float MIN_PWM = 22.0;

// 11 pulses x 34:1 gearbox
const float CPR = 374.0;
const float WHEEL_DIA = 6.5;
const float CM_PER_COUNT = PI * WHEEL_DIA / CPR;

const float DT = 0.005;
const byte LOOP_MS = 5;
const byte TIMEOUT_MS = 20;
const byte SPEED_DIV = 2;
const byte START_COUNT = 100;
const byte FULL_COUNT = 200;

volatile long countL = 0;
volatile long countR = 0;
volatile bool ready = false;
volatile byte ticks = 0;
volatile byte idle = 0;

int ax = 0;
int az = 0;
int gy = 0;

float gyOff = 0;
float angle = 0;
float rate = 0;

bool balancing = false;
bool locked = false;
byte upCount = 0;
byte speedCount = 0;
byte fullCount = 0;
float target = BALANCE_ANGLE;
float integral = 0;
float pos = 0;
float speed = 0;
float turn = 0;

void setup() {
  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);
  pinMode(BIN1, OUTPUT);
  pinMode(BIN2, OUTPUT);
  pinMode(PWMA, OUTPUT);
  pinMode(PWMB, OUTPUT);
  pinMode(STBY, OUTPUT);
  pinMode(LED, OUTPUT);
  pinMode(ENC_LA, INPUT_PULLUP);
  pinMode(ENC_LB, INPUT_PULLUP);
  pinMode(ENC_RA, INPUT_PULLUP);
  pinMode(ENC_RB, INPUT_PULLUP);
  stopMotors();

  Wire.begin();
  Wire.setClock(400000);
  setupMPU();

  digitalWrite(LED, HIGH);
  delay(1000);
  calibrateGyro();
  angle = accAngle();
  digitalWrite(LED, LOW);

  attachInterrupt(digitalPinToInterrupt(ENC_LA), encL, RISING);
  attachInterrupt(digitalPinToInterrupt(ENC_RA), encR, RISING);
  setupTimers();
}

void loop() {
  if (!ready) return;
  ready = false;
  idle = 0;

  if (!updateAngle()) {
    stopMotors();
    return;
  }

  if (!balancing) {
    checkStart();
  } else if (abs(angle - BALANCE_ANGLE) > FALL_ANGLE) {
    stopMotors();
  } else {
    balance();
  }
}

void setupTimers() {
  // 31 kHz PWM on D9 and D10
  TCCR1B = (TCCR1B & 0xF8) | _BV(CS10);

  // timer2 every 1 ms
  noInterrupts();
  TCCR2A = _BV(WGM21);
  TCCR2B = _BV(CS22) | _BV(CS20);
  OCR2A = 124;
  TCNT2 = 0;
  TIMSK2 = _BV(OCIE2A);
  interrupts();
}

ISR(TIMER2_COMPA_vect) {
  ticks++;
  if (ticks >= LOOP_MS) {
    ticks = 0;
    ready = true;
  }

  // motors off if loop() gets stuck on I2C
  idle++;
  if (idle == TIMEOUT_MS) digitalWrite(STBY, LOW);
}

void encL() {
  if (digitalRead(ENC_LB) == HIGH) countL++;
  else countL--;
}

void encR() {
  if (digitalRead(ENC_RB) == HIGH) countR++;
  else countR--;
}

void setupMPU() {
  writeReg(0x6B, 0x01);  // wake up
  writeReg(0x1A, 0x03);  // 44 Hz low-pass filter
  writeReg(0x1B, 0x08);  // gyro range 500 deg/s
  writeReg(0x1C, 0x00);  // accelerometer range 2 g
}

void writeReg(byte reg, byte value) {
  Wire.beginTransmission(MPU);
  Wire.write(reg);
  Wire.write(value);
  if (Wire.endTransmission() != 0) errorBlink();
}

bool readMPU() {
  Wire.beginTransmission(MPU);
  Wire.write((byte)0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(MPU, (byte)14) != 14) return false;

  ax = readWord();
  readWord();
  az = readWord();
  readWord();
  readWord();
  gy = readWord();
  readWord();
  return true;
}

int readWord() {
  byte high = Wire.read();
  byte low = Wire.read();
  return (int16_t)((high << 8) | low);
}

void calibrateGyro() {
  long total;
  int lo;
  int hi;

  do {
    total = 0;
    lo = 32767;
    hi = -32768;
    for (int i = 0; i < 500; i++) {
      if (!readMPU()) errorBlink();
      total += gy;
      lo = min(lo, gy);
      hi = max(hi, gy);
      delay(3);
    }
  } while ((long)hi - lo > 200);

  gyOff = total / 500.0;
}

float accAngle() {
  return atan2(-(float)ax, (float)az) * RAD_TO_DEG;
}

bool updateAngle() {
  if (!readMPU()) return false;
  rate = (gy - gyOff) / GYRO_SCALE;
  angle = 0.98 * (angle + rate * DT) + 0.02 * accAngle();
  return true;
}

void checkStart() {
  // lay it down to unlock
  if (abs(angle - BALANCE_ANGLE) > FALL_ANGLE) locked = false;
  if (locked) return;

  if (abs(angle - BALANCE_ANGLE) > START_ANGLE) {
    upCount = 0;
    return;
  }

  upCount++;
  if (upCount < START_COUNT) return;

  noInterrupts();
  countL = 0;
  countR = 0;
  interrupts();

  balancing = true;
  digitalWrite(LED, HIGH);
  digitalWrite(STBY, HIGH);
}

void balance() {
  speedCount++;
  if (speedCount >= SPEED_DIV) {
    speedCount = 0;
    updateTarget();
  }

  float error = angle - target;
  integral = constrain(integral + error * DT, -I_MAX, I_MAX);
  float output = KP * error + KI * integral + KD * rate;
  drive(output - turn, output + turn);

  // lifted or jammed: 1 s at full power
  if (abs(output) < 255) fullCount = 0;
  else fullCount++;
  if (fullCount >= FULL_COUNT) {
    stopMotors();
    locked = true;
  }
}

void updateTarget() {
  noInterrupts();
  long left = countL;
  long right = countR;
  interrupts();

  float newPos = (left + right) * CM_PER_COUNT / 2;
  float newSpeed = (newPos - pos) / (SPEED_DIV * DT);
  pos = newPos;
  speed = 0.4 * speed + 0.6 * newSpeed;

  float lean = KV * speed + KX * pos;
  target = BALANCE_ANGLE - constrain(lean, -MAX_LEAN, MAX_LEAN);
  turn = constrain(KT * (left - right), -MAX_TURN, MAX_TURN);
}

void stopMotors() {
  digitalWrite(STBY, LOW);
  digitalWrite(LED, LOW);
  drive(0, 0);

  balancing = false;
  upCount = 0;
  speedCount = 0;
  fullCount = 0;
  target = BALANCE_ANGLE;
  integral = 0;
  pos = 0;
  speed = 0;
  turn = 0;
}

void drive(float left, float right) {
  setMotor(AIN1, AIN2, PWMA, left);
  setMotor(BIN1, BIN2, PWMB, right);
}

void setMotor(byte in1, byte in2, byte pwm, float power) {
  float duty = 0;
  if (abs(power) >= 1) duty = min(abs(power) + MIN_PWM, 255.0);

  digitalWrite(in1, power > 0 ? HIGH : LOW);
  digitalWrite(in2, power < 0 ? HIGH : LOW);
  analogWrite(pwm, duty);
}

void errorBlink() {
  while (true) {
    digitalWrite(LED, HIGH);
    delay(100);
    digitalWrite(LED, LOW);
    delay(100);
  }
}
