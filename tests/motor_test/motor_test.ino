// Jayam Srivastava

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

volatile long countL = 0;
volatile long countR = 0;

void setup() {
  Serial.begin(115200);
  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);
  pinMode(BIN1, OUTPUT);
  pinMode(BIN2, OUTPUT);
  pinMode(PWMA, OUTPUT);
  pinMode(PWMB, OUTPUT);
  pinMode(STBY, OUTPUT);
  pinMode(ENC_LA, INPUT_PULLUP);
  pinMode(ENC_LB, INPUT_PULLUP);
  pinMode(ENC_RA, INPUT_PULLUP);
  pinMode(ENC_RB, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(ENC_LA), encL, RISING);
  attachInterrupt(digitalPinToInterrupt(ENC_RA), encR, RISING);

  // 31 kHz PWM on D9 and D10
  TCCR1B = (TCCR1B & 0xF8) | _BV(CS10);
  digitalWrite(STBY, HIGH);
  delay(3000);

  Serial.println(F("Left forward"));
  run(100, 0);
  Serial.println(F("Right forward"));
  run(0, 100);
  Serial.println(F("Both backward"));
  run(-100, -100);
  findMinPwm();
  digitalWrite(STBY, LOW);
  resetCounts();
  Serial.println(F("Turn the wheels by hand"));
}

void loop() {
  printCounts();
  delay(500);
}

void run(int left, int right) {
  resetCounts();
  drive(left, right);
  delay(1500);
  drive(0, 0);
  delay(500);
  printCounts();
}

void findMinPwm() {
  bool foundL = false;
  bool foundR = false;
  resetCounts();

  for (int power = 0; power <= 120 && !(foundL && foundR); power++) {
    drive(power, power);
    delay(100);
    noInterrupts();
    long left = countL;
    long right = countR;
    interrupts();

    if (!foundL && abs(left) > 5) {
      foundL = true;
      Serial.print(F("Left starts at PWM "));
      Serial.println(power);
    }
    if (!foundR && abs(right) > 5) {
      foundR = true;
      Serial.print(F("Right starts at PWM "));
      Serial.println(power);
    }
  }
  drive(0, 0);
}

void resetCounts() {
  noInterrupts();
  countL = 0;
  countR = 0;
  interrupts();
}

void printCounts() {
  noInterrupts();
  long left = countL;
  long right = countR;
  interrupts();
  Serial.print(F("Counts: left "));
  Serial.print(left);
  Serial.print(F(", right "));
  Serial.println(right);
}

void encL() {
  if (digitalRead(ENC_LB) == HIGH) countL++;
  else countL--;
}

void encR() {
  if (digitalRead(ENC_RB) == HIGH) countR++;
  else countR--;
}

void drive(int left, int right) {
  setMotor(AIN1, AIN2, PWMA, left);
  setMotor(BIN1, BIN2, PWMB, right);
}

void setMotor(byte in1, byte in2, byte pwm, int power) {
  digitalWrite(in1, power > 0 ? HIGH : LOW);
  digitalWrite(in2, power < 0 ? HIGH : LOW);
  analogWrite(pwm, abs(power));
}
