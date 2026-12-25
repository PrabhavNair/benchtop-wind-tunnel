// Wind tunnel controller - ESP32 + ARCTIC P12 PWM fan + Sensirion SDP810-125Pa
// Wiring:
//   fan blue (PWM) -> GPIO 5, fan green (tach) -> GPIO 27
//   12V supply GND tied to ESP32 GND or PWM doesn't work
//   SDP810: VDD -> 3.3V, GND -> GND, SDA -> GPIO 21, SCL -> GPIO 22 (same bus as the OLED)
//   pitot tip (total) -> SDP "+" port, pitot side holes (static) -> SDP "-" port
// Serial @ 115200: "fan <0-255>", "status", "zero", "measure", "sweep"

#include <Wire.h>
#include <math.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

const int FAN_PWM_PIN  = 5;
const int FAN_TACH_PIN = 27;   // add a 10k pullup to 3.3V if rpm reads 0

const int PWM_FREQ = 25000;    // 4-pin fans expect 25 kHz
const int PWM_BITS = 8;

const uint8_t SDP_ADDR = 0x25;
const float P_ATM = 101325.0;  // no barometer, so assume sea level
const float R_AIR = 287.05;

Adafruit_SSD1306 display(128, 64, &Wire, -1);
bool haveDisplay = false;
bool haveSdp = false;

int fanDuty = 140;
volatile unsigned long tachPulses = 0;
unsigned long lastRpmCalc = 0;
unsigned long rpm = 0;

float dpOffset = 0;            // set by "zero" with the fan off
float dpSum = 0;
int dpCount = 0;
float dpAvg = 0;
float tempC = 20;
float airSpeed = 0;

char lineBuf[32];
int lineLen = 0;

void IRAM_ATTR onTachPulse() {
  tachPulses++;
}

void setFanDuty(int duty) {
  fanDuty = constrain(duty, 0, 255);
  ledcWrite(FAN_PWM_PIN, fanDuty);
}

// fan gives 2 tach pulses per revolution
void updateRpm() {
  unsigned long now = millis();
  unsigned long elapsed = now - lastRpmCalc;
  if (elapsed < 1000) return;
  noInterrupts();
  unsigned long pulses = tachPulses;
  tachPulses = 0;
  interrupts();
  rpm = (pulses * 60000UL) / (2UL * elapsed);
  lastRpmCalc = now;
}

// ---- SDP810 ----

// Sensirion CRC-8: poly 0x31, init 0xFF
uint8_t crc8(const uint8_t *data, int len) {
  uint8_t crc = 0xFF;
  for (int i = 0; i < len; i++) {
    crc ^= data[i];
    for (int b = 0; b < 8; b++) crc = (crc & 0x80) ? (crc << 1) ^ 0x31 : (crc << 1);
  }
  return crc;
}

// continuous differential pressure, averaged internally until each read
bool sdpStart() {
  Wire.beginTransmission(SDP_ADDR);
  Wire.write(0x36);
  Wire.write(0x15);
  if (Wire.endTransmission() != 0) return false;
  delay(20);   // first valid reading takes a few ms
  return true;
}

bool sdpRead(float &dp, float &t) {
  uint8_t buf[9];
  if (Wire.requestFrom(SDP_ADDR, (uint8_t)9) != 9) return false;
  for (int i = 0; i < 9; i++) buf[i] = Wire.read();
  for (int i = 0; i < 9; i += 3) {
    if (crc8(&buf[i], 2) != buf[i + 2]) return false;
  }
  int16_t rawDp = (buf[0] << 8) | buf[1];
  int16_t rawT  = (buf[3] << 8) | buf[4];
  int16_t scale = (buf[6] << 8) | buf[7];   // 240 per Pa on the 125 Pa part
  if (scale == 0) return false;
  dp = (float)rawDp / scale;
  t = rawT / 200.0;
  return true;
}

// Bernoulli: v = sqrt(2 dp / rho), rho from the sensor's own temperature
float speedFromDp(float dp, float t) {
  if (dp <= 0) return 0;
  float rho = P_ATM / (R_AIR * (t + 273.15));
  return sqrt(2.0 * dp / rho);
}

// background sampling, 10 Hz
void sampleAir() {
  static unsigned long last = 0;
  if (!haveSdp || millis() - last < 100) return;
  last = millis();
  float dp, t;
  if (sdpRead(dp, t)) {
    dpSum += dp;
    dpCount++;
    tempC = t;
  }
}

// blocking average over ms milliseconds, used by zero/measure/sweep
int averageAir(unsigned long ms, float &meanDp, float &meanV, float &stdV) {
  float sumDp = 0, sumV = 0, sumV2 = 0;
  int n = 0;
  unsigned long start = millis();
  while (millis() - start < ms) {
    float dp, t;
    if (sdpRead(dp, t)) {
      tempC = t;
      float v = speedFromDp(dp - dpOffset, t);
      sumDp += dp;
      sumV += v;
      sumV2 += v * v;
      n++;
    }
    updateRpm();
    delay(100);
  }
  if (n == 0) return 0;
  meanDp = sumDp / n;
  meanV = sumV / n;
  stdV = sqrt(fmax(0.0, sumV2 / n - meanV * meanV));
  return n;
}

// sensor reads a tiny nonzero value with no flow; at ~1 Pa that matters
void zeroSensor() {
  int oldDuty = fanDuty;
  Serial.println("zeroing: fan off for 8 s, keep the tunnel still");
  setFanDuty(0);
  delay(5000);
  float meanDp, meanV, stdV;
  float savedOffset = dpOffset;
  dpOffset = 0;
  if (averageAir(3000, meanDp, meanV, stdV) > 0) {
    dpOffset = meanDp;
    Serial.print("offset = ");
    Serial.print(dpOffset, 3);
    Serial.println(" Pa");
  } else {
    dpOffset = savedOffset;
    Serial.println("zero failed, no sensor readings");
  }
  setFanDuty(oldDuty);
}

// 10 s average at the current duty
void measure() {
  Serial.println("measuring for 10 s...");
  float meanDp, meanV, stdV;
  int n = averageAir(10000, meanDp, meanV, stdV);
  if (n == 0) {
    Serial.println("no sensor readings");
    return;
  }
  Serial.print("duty=");
  Serial.print(fanDuty);
  Serial.print(" rpm=");
  Serial.print(rpm);
  Serial.print(" dp=");
  Serial.print(meanDp - dpOffset, 3);
  Serial.print(" Pa v=");
  Serial.print(meanV, 3);
  Serial.print(" +/- ");
  Serial.print(stdV, 3);
  Serial.print(" m/s n=");
  Serial.println(n);
}

// ---- output ----

void updateDisplay() {
  if (!haveDisplay) return;
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print("Fan duty: ");
  display.print(fanDuty);
  display.println("/255");
  display.setCursor(0, 16);
  display.print("RPM:      ");
  display.println(rpm);
  if (haveSdp) {
    display.setCursor(0, 32);
    display.print("Air:      ");
    display.print(airSpeed, 2);
    display.println(" m/s");
    display.setCursor(0, 48);
    display.print("dp:       ");
    display.print(dpAvg, 2);
    display.println(" Pa");
  }
  display.display();
}

void printStatus() {
  Serial.print("duty=");
  Serial.print(fanDuty);
  Serial.print(" rpm=");
  Serial.print(rpm);
  if (haveSdp) {
    Serial.print(" dp=");
    Serial.print(dpAvg, 3);
    Serial.print(" Pa v=");
    Serial.print(airSpeed, 3);
    Serial.print(" m/s T=");
    Serial.print(tempC, 1);
    Serial.print(" C");
  }
  Serial.println();
}

// steps duty up and logs rpm + airspeed at each step, as CSV
void sweep() {
  Serial.println("duty,rpm,dp_pa,v_ms,v_std");
  for (int duty = 0; duty <= 255; duty += 15) {
    setFanDuty(duty);
    delay(3000);   // let it spin up/down first
    noInterrupts(); tachPulses = 0; interrupts();
    lastRpmCalc = millis();
    float meanDp = 0, meanV = 0, stdV = 0;
    if (haveSdp) averageAir(2000, meanDp, meanV, stdV);
    else delay(2000);
    updateRpm();
    Serial.print(duty);
    Serial.print(",");
    Serial.print(rpm);
    Serial.print(",");
    Serial.print(meanDp - dpOffset, 3);
    Serial.print(",");
    Serial.print(meanV, 3);
    Serial.print(",");
    Serial.println(stdV, 3);
    updateDisplay();
  }
  Serial.println("sweep done");
}

void handleCommand(const char *cmd) {
  if (strncmp(cmd, "fan ", 4) == 0) {
    setFanDuty(atoi(cmd + 4));
    Serial.print("fan duty set to ");
    Serial.println(fanDuty);
    updateDisplay();
  } else if (strcmp(cmd, "status") == 0) {
    printStatus();
  } else if (strcmp(cmd, "zero") == 0) {
    if (haveSdp) zeroSensor(); else Serial.println("no SDP810");
  } else if (strcmp(cmd, "measure") == 0) {
    if (haveSdp) measure(); else Serial.println("no SDP810");
  } else if (strcmp(cmd, "sweep") == 0) {
    sweep();
  } else if (cmd[0] != '\0') {
    Serial.println("unknown command - use: fan <0-255>, status, zero, measure, sweep");
  }
}

void readSerial() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      lineBuf[lineLen] = '\0';
      handleCommand(lineBuf);
      lineLen = 0;
    } else if (lineLen < (int)sizeof(lineBuf) - 1) {
      lineBuf[lineLen++] = c;
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);

  ledcAttach(FAN_PWM_PIN, PWM_FREQ, PWM_BITS);   // core 3.x API
  setFanDuty(fanDuty);

  pinMode(FAN_TACH_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(FAN_TACH_PIN), onTachPulse, FALLING);
  lastRpmCalc = millis();

  Wire.begin(21, 22);
  haveDisplay = display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  if (!haveDisplay) Serial.println("no OLED found, skipping display");

  haveSdp = sdpStart();
  if (!haveSdp) Serial.println("no SDP810 at 0x25, check SDA/SCL/3.3V");

  Serial.println("ready: fan <0-255> / status / zero / measure / sweep");
}

void loop() {
  readSerial();
  updateRpm();
  sampleAir();

  static unsigned long lastPrint = 0;
  if (millis() - lastPrint >= 1000) {
    lastPrint = millis();
    if (dpCount > 0) {
      dpAvg = dpSum / dpCount - dpOffset;
      dpSum = 0;
      dpCount = 0;
      airSpeed = speedFromDp(dpAvg, tempC);
    }
    printStatus();
    updateDisplay();
  }
}
