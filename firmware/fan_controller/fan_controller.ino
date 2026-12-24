/*
  Benchtop wind tunnel fan controller (ESP32)

  Drives an ARCTIC P12 PWM 4-pin fan and reads its speed back.
    - PWM:  ESP32 GPIO 5  -> fan blue wire   (25 kHz, 8-bit, 0-255)
    - Tach: ESP32 GPIO 27 <- fan green wire  (2 pulses per revolution)
    - Power: fan yellow -> 12 V supply +, fan black -> 12 V supply -
    - The 12 V supply - MUST also connect to an ESP32 GND pin.
  Optional SSD1306 OLED: SDA -> GPIO 21, SCL -> GPIO 22.
  Mist modules are switched on by hand; they are not controlled here.

  Serial Monitor (115200 baud, "Newline" line ending):
    fan <0-255>   set fan duty, e.g. "fan 120"
    status        print duty and measured RPM
    sweep         step duty 0 -> 255 and print a duty,rpm table

  Requires ESP32 Arduino core 3.x (ledcAttach / ledcWrite by pin).
*/

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ---- Pins ------------------------------------------------------------------
const int FAN_PWM_PIN  = 5;   // fan blue wire
const int FAN_TACH_PIN = 27;  // fan green wire (add a 10k pull-up to 3.3 V if RPM reads 0 or jumps)

// ---- PWM settings ------------------------------------------------------------
const int PWM_FREQ_HZ = 25000;  // 4-pin fan standard
const int PWM_BITS    = 8;      // duty 0-255

// ---- OLED --------------------------------------------------------------------
Adafruit_SSD1306 display(128, 64, &Wire, -1);
bool haveDisplay = false;

// ---- State -------------------------------------------------------------------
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

// Counts tach pulses over the last interval; the fan gives 2 pulses per revolution.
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

// Steps through duty values, waits for the fan to settle, prints a CSV table.
void sweep() {
  Serial.println("duty,rpm");
  for (int duty = 0; duty <= 255; duty += 15) {
    setFanDuty(duty);
    delay(3000);                // let the fan settle
    noInterrupts(); tachPulses = 0; interrupts();
    lastRpmCalc = millis();
    delay(2000);                // measure for 2 s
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

  ledcAttach(FAN_PWM_PIN, PWM_FREQ_HZ, PWM_BITS);
  setFanDuty(fanDuty);

  pinMode(FAN_TACH_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(FAN_TACH_PIN), onTachPulse, FALLING);
  lastRpmCalc = millis();

  Wire.begin(21, 22);
  haveDisplay = display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  if (!haveDisplay) Serial.println("No OLED found, continuing without display");

  Serial.println("Fan controller ready. Commands: fan <0-255>, status, sweep");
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
