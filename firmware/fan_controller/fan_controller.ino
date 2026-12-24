// Wind tunnel fan controller - ESP32 + ARCTIC P12 PWM
// Wiring: blue (PWM) -> GPIO 5, green (tach) -> GPIO 27
// 12V supply GND has to be tied to ESP32 GND or PWM doesn't work
// Serial @ 115200: "fan <0-255>", "status", "sweep"

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

const int FAN_PWM_PIN  = 5;
const int FAN_TACH_PIN = 27;   // add a 10k pullup to 3.3V if rpm reads 0

const int PWM_FREQ = 25000;    // 4-pin fans expect 25 kHz
const int PWM_BITS = 8;

Adafruit_SSD1306 display(128, 64, &Wire, -1);
bool haveDisplay = false;

int fanDuty = 140;
volatile unsigned long tachPulses = 0;
unsigned long lastRpmCalc = 0;
unsigned long rpm = 0;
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
  display.display();
}

void printStatus() {
  Serial.print("duty=");
  Serial.print(fanDuty);
  Serial.print(" rpm=");
  Serial.println(rpm);
}

// steps duty up and logs rpm at each step (for the duty vs rpm plot)
void sweep() {
  Serial.println("duty,rpm");
  for (int duty = 0; duty <= 255; duty += 15) {
    setFanDuty(duty);
    delay(3000);   // let it spin up/down first
    noInterrupts(); tachPulses = 0; interrupts();
    lastRpmCalc = millis();
    delay(2000);
    updateRpm();
    Serial.print(duty);
    Serial.print(",");
    Serial.println(rpm);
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
  } else if (strcmp(cmd, "sweep") == 0) {
    sweep();
  } else if (cmd[0] != '\0') {
    Serial.println("unknown command - use: fan <0-255>, status, sweep");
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

  Serial.println("ready: fan <0-255> / status / sweep");
}

void loop() {
  readSerial();
  updateRpm();

  static unsigned long lastPrint = 0;
  if (millis() - lastPrint >= 1000) {
    lastPrint = millis();
    printStatus();
    updateDisplay();
  }
}
