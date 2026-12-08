#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPR121.h>

// IR LED PWM outputs (LED1..LED5)
const uint8_t LED_PINS[] = {7, 6, 5, 4, 3};
const size_t NUM_LED_PINS = sizeof(LED_PINS) / sizeof(LED_PINS[0]);

// Solenoid valve outputs (VLV1..VLV4), toggled together every VLV_PERIOD_MS
const unsigned long VLV_PERIOD_MS = 1000;
const uint8_t VLV_PINS[] = {13, 12, 11, 10};
const size_t NUM_VLV_PINS = sizeof(VLV_PINS) / sizeof(VLV_PINS[0]);

// 5 V TTL sync outputs (TTL1..TTL5), alternating between even and odd groups
const uint8_t TTL_PINS[] = {40, 41, 42, 43, 44};
const size_t NUM_TTL_PINS = sizeof(TTL_PINS) / sizeof(TTL_PINS[0]);
const unsigned long TTL_PERIOD_MS = 2000;

// Continuous buzzer output
const uint8_t BUZZER_PIN = 8;
const unsigned int TONE_FREQ = 440; // Hz

// MPR121 capacitive touch sensor configuration
const uint8_t SENSOR_PIN = 0; // Electrode ELE0
const uint8_t PROG_TOUCH = 12;
const uint8_t PROG_RELEASE = 6;
const uint8_t DEBOUNCE_CONFIG = 0x22;

// LED blanking duration after a touch event
const unsigned long LED_OFF_MS = 1000;

Adafruit_MPR121 cap = Adafruit_MPR121();
bool mprReady = false;

bool initMPR121() {
  const uint8_t addrs[] = {0x5A, 0x5B, 0x5C, 0x5D};
  for (size_t i = 0; i < sizeof(addrs); i++) {
    if (cap.begin(addrs[i], &Wire, PROG_TOUCH, PROG_RELEASE, true)) {
      cap.writeRegister(MPR121_DEBOUNCE, DEBOUNCE_CONFIG);
      delay(300); // Allow baseline tracking filters to settle
      Serial.print(F("[MPR121] OK, adres 0x"));
      Serial.println(addrs[i], HEX);
      return true;
    }
  }
  Serial.println(F("[MPR121] Nie znaleziono modulu (SDA=20, SCL=21)"));
  return false;
}

void setLeds(uint8_t brightness) {
  for (size_t i = 0; i < NUM_LED_PINS; i++) {
    analogWrite(LED_PINS[i], brightness);
  }
}

// Smooth PWM breathing cycle period
const unsigned long LED_PWM_PERIOD_MS = 2000;

uint8_t breathingBrightness(unsigned long now) {
  float phase = (float)(now % LED_PWM_PERIOD_MS) * (2.0f * PI / (float)LED_PWM_PERIOD_MS);
  float norm = (sin(phase - PI / 2.0f) + 1.0f) / 2.0f; // Normalized 0.0..1.0
  return (uint8_t)(norm * norm * 255.0f);              // Quadratic gamma approximation
}

void setup() {
  Serial.begin(115200);

  for (size_t i = 0; i < NUM_LED_PINS; i++) {
    pinMode(LED_PINS[i], OUTPUT);
  }
  setLeds(0);

  for (size_t i = 0; i < NUM_TTL_PINS; i++) {
    pinMode(TTL_PINS[i], OUTPUT);
    digitalWrite(TTL_PINS[i], LOW);
  }

  for (size_t i = 0; i < NUM_VLV_PINS; i++) {
    pinMode(VLV_PINS[i], OUTPUT);
    digitalWrite(VLV_PINS[i], LOW);
  }

  pinMode(BUZZER_PIN, OUTPUT);
  tone(BUZZER_PIN, TONE_FREQ); // Continuous tone

  mprReady = initMPR121();
}

void loop() {
  unsigned long now = millis();

  // Alternate TTL outputs between group A (TTL1, TTL3, TTL5) and group B (TTL2, TTL4)
  bool phase = ((now / TTL_PERIOD_MS) % 2) == 0;
  for (size_t i = 0; i < NUM_TTL_PINS; i++) {
    bool groupA = (i % 2) == 0;
    digitalWrite(TTL_PINS[i], (groupA == phase) ? HIGH : LOW);
  }

  // Toggle all solenoid valves simultaneously
  bool vlvOpen = ((now / VLV_PERIOD_MS) % 2) == 0;
  for (size_t i = 0; i < NUM_VLV_PINS; i++) {
    digitalWrite(VLV_PINS[i], vlvOpen ? HIGH : LOW);
  }

  // Periodically retry MPR121 initialization if offline
  static unsigned long lastRetry = 0;
  if (!mprReady && now - lastRetry > 2000) {
    lastRetry = now;
    mprReady = initMPR121();
  }

  // Poll touch state from MPR121
  bool touched = false;
  if (mprReady) {
    uint16_t status = cap.touched();
    if (status == 0xFFFF) { // I2C read failure / disconnected sensor
      Serial.println(F("[MPR121] Utracono polaczenie"));
      mprReady = false;
    } else {
      touched = (status & (1 << SENSOR_PIN)) != 0;
    }
  }

  // Blank LEDs for LED_OFF_MS on rising touch edge
  static bool lastTouched = false;
  static bool ledsOff = false;
  static unsigned long ledsOffSince = 0;

  if (touched && !lastTouched) {
    Serial.println(F("[DOTYK] Wykryto dotyk!"));
    ledsOff = true;
    ledsOffSince = now;
  } else if (!touched && lastTouched) {
    Serial.println(F("[DOTYK] Puszczono"));
  }
  lastTouched = touched;

  if (ledsOff && now - ledsOffSince >= LED_OFF_MS) {
    ledsOff = false;
  }

  // Drive LED PWM breathing unless blanked by a recent touch
  setLeds(ledsOff ? 0 : breathingBrightness(now));

  delay(10);
}
