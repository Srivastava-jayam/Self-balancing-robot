// Jayam Srivastava

#include <Wire.h>

const byte MPU = 0x68;
const float GYRO_SCALE = 65.5;
const unsigned long LOOP_US = 5000;

int ax = 0;
int az = 0;
int gy = 0;

float gyOff = 0;
float angle = 0;
byte steps = 0;
unsigned long last = 0;

void setup() {
  Serial.begin(115200);
  Wire.begin();
  Wire.setClock(400000);

  writeReg(0x6B, 0x01);
  writeReg(0x1A, 0x03);
  writeReg(0x1B, 0x08);
  writeReg(0x1C, 0x00);

  // keep it still here
  delay(1000);
  long total = 0;
  for (int i = 0; i < 500; i++) {
    readMPU();
    total += gy;
    delay(3);
  }
  gyOff = total / 500.0;
  angle = accAngle();
  last = micros();
}

void loop() {
  if (micros() - last < LOOP_US) return;
  last += LOOP_US;

  readMPU();
  float raw = accAngle();
  float rate = (gy - gyOff) / GYRO_SCALE;
  angle = 0.98 * (angle + rate * 0.005) + 0.02 * raw;

  steps++;
  if (steps >= 4) {
    steps = 0;
    Serial.print(raw);
    Serial.print(',');
    Serial.println(angle);
  }
}

float accAngle() {
  return atan2(-(float)ax, (float)az) * RAD_TO_DEG;
}

void writeReg(byte reg, byte value) {
  Wire.beginTransmission(MPU);
  Wire.write(reg);
  Wire.write(value);
  if (Wire.endTransmission() != 0) noSensor();
}

void readMPU() {
  Wire.beginTransmission(MPU);
  Wire.write((byte)0x3B);
  if (Wire.endTransmission(false) != 0) noSensor();
  if (Wire.requestFrom(MPU, (byte)14) != 14) noSensor();

  ax = readWord();
  readWord();
  az = readWord();
  readWord();
  readWord();
  gy = readWord();
  readWord();
}

int readWord() {
  byte high = Wire.read();
  byte low = Wire.read();
  return (int16_t)((high << 8) | low);
}

void noSensor() {
  while (true) {
    Serial.println(F("MPU6050 not responding, check A4 and A5"));
    delay(1000);
  }
}
