#include <DHT.h>

// -------- PIN CONFIGURATION --------
#define PIR_PIN 2
#define DHT_PIN 4
#define DHT_TYPE DHT11

#define LDR_PIN A0

#define FAN_PIN 9

#define LIGHT1 5
#define LIGHT2 6
#define LIGHT3 7
#define LIGHT4 8

// -------- SENSOR SETUP --------
DHT dht(DHT_PIN, DHT_TYPE);

// -------- PROJECT SETTINGS --------
const unsigned long absenceDelay = 30000; // 30 seconds

const float fanOnTemp = 30.0;
const float fanOffTemp = 28.0;

int darkThreshold = 400;

// true = LDR reading is lower in darkness
// false = LDR reading is higher in darkness
bool darkWhenLow = true;

// -------- VARIABLES --------
unsigned long lastMotion = 0;
unsigned long lastDHTRead = 0;

bool motionSeen = false;
bool fanState = false;
bool temperatureValid = false;

float temperature = 0;

// -------- LIGHT CONTROL --------
void allLightsOff() {
  digitalWrite(LIGHT1, LOW);
  digitalWrite(LIGHT2, LOW);
  digitalWrite(LIGHT3, LOW);
  digitalWrite(LIGHT4, LOW);
}

void allLightsOn() {
  digitalWrite(LIGHT1, HIGH);
  digitalWrite(LIGHT2, HIGH);
  digitalWrite(LIGHT3, HIGH);
  digitalWrite(LIGHT4, HIGH);
}

// -------- SETUP --------
void setup() {

  Serial.begin(9600);

  pinMode(PIR_PIN, INPUT);
  pinMode(FAN_PIN, OUTPUT);

  pinMode(LIGHT1, OUTPUT);
  pinMode(LIGHT2, OUTPUT);
  pinMode(LIGHT3, OUTPUT);
  pinMode(LIGHT4, OUTPUT);

  dht.begin();

  allLightsOff();
  digitalWrite(FAN_PIN, LOW);

  Serial.println("SMART CLASSROOM ENERGY GUARDIAN");
  Serial.println("System starting...");

  // Allow PIR sensor to stabilize
  delay(30000);

  Serial.println("System ready!");
}

// -------- MAIN LOOP --------
void loop() {

  // 1. DETECT MOVEMENT
  int pirValue = digitalRead(PIR_PIN);

  if (pirValue == HIGH) {
    lastMotion = millis();
    motionSeen = true;
  }

  // 2. CHECK CLASSROOM OCCUPANCY
  bool occupied = motionSeen &&
                  (millis() - lastMotion < absenceDelay);

  // 3. READ LIGHT SENSOR
  int lightValue = analogRead(LDR_PIN);

  bool isDark;

  if (darkWhenLow) {
    isDark = (lightValue < darkThreshold);
  } else {
    isDark = (lightValue > darkThreshold);
  }

  // 4. READ TEMPERATURE EVERY 2 SECONDS
  if (millis() - lastDHTRead >= 2000) {

    lastDHTRead = millis();

    float newTemperature = dht.readTemperature();

    if (!isnan(newTemperature)) {
      temperature = newTemperature;
      temperatureValid = true;
    } else {
      temperatureValid = false;
      Serial.println("DHT11 reading error!");
    }
  }

  // 5. CONTROL CLASSROOM LIGHTS
  if (occupied && isDark) {
    allLightsOn();
  } else {
    allLightsOff();
  }

  // 6. CONTROL FAN
  if (!occupied || !temperatureValid) {

    fanState = false;

  } else {

    if (temperature >= fanOnTemp) {
      fanState = true;
    }

    if (temperature <= fanOffTemp) {
      fanState = false;
    }
  }

  digitalWrite(FAN_PIN, fanState ? HIGH : LOW);

  // 7. DISPLAY INFORMATION
  Serial.print("PIR: ");
  Serial.print(pirValue);

  Serial.print(" | Occupied: ");
  Serial.print(occupied ? "YES" : "NO");

  Serial.print(" | Light: ");
  Serial.print(lightValue);

  Serial.print(" | Dark: ");
  Serial.print(isDark ? "YES" : "NO");

  Serial.print(" | Temperature: ");

  if (temperatureValid) {
    Serial.print(temperature);
    Serial.print(" C");
  } else {
    Serial.print("Unavailable");
  }

  Serial.print(" | Fan: ");
  Serial.println(fanState ? "ON" : "OFF");

  delay(300);
}
