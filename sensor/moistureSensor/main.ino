#include <WiFi.h>
#include <HTTPClient.h>
#include "credentials.h"
#include "pins.h"

#define IRRIGATION_ON 30
#define IRRIGATION_OFF 60
#define DRAIN_ON 85
#define DRAIN_OFF 75
#define MAX_IRRIGATION_TIME 30000UL
#define MAX_DRAIN_TIME 60000UL
#define SOAK_TIME 60000UL
#define COOL_DOWN 30000UL
#define TELEMENTARY_INTERVAL 15000UL

bool irrigationRunning = false;
bool drainRunning = false;
bool fault = false;

unsigned long pumpStarted = 0;
unsigned long pumpStopped = 0;
unsigned long lastPumpStopped = 0;
unsigned long lastTelementary = 0;
unsigned long lastSoak = 0;

int sensorValue = 0;
float moisturePercent = 0.0f;

const RELAY_ON = LOW;
const RELAY_OFF = HIGH;
const int moistureSensorPin = pins::moistureSensorPin[0];
const int drySensorValue = 4095;  // 12-bit ADC dry
const int wetSensorValue = 700;   // 12-bit ADC wet


bool connectWifi(const char *ssid, const char *password) {
  if (WiFi.status() == WL_CONNECTED) {
    return true;
    }
  Serial.println(F("Connecting to Wi-Fi..."));
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    ledResponse(pins::badResponseLed[0], 1, 150);
    attempts++;
    delay(500);
    }
  if (WiFi.status() == WL_CONNECTED) {
    ledResponse(pins::goodResponseLed[0], 2, 150);
    Serial.print(F("Wi-Fi OK IP="));
    Serial.println(WiFi.localIP());
    return true;
    }
  Serial.println(F("Wi-Fi failed — check SSID/password"));
  return false;
  }

bool isLowLevel(int value) {
  if (value < IRRIGATION_ON) {
    return true;
    } else {
    return false;
    }
  }

bool sumPHasWater() {
  return digitalRead(pins::floatPin[1]) == LOW;
  }

bool coolDownComplete() {
  return millis() - lastPumpStopped >= COOL_DOWN;
  }

void stopPumps() {
  digitalWrite(pins::irrigationRelay[1], RELAY_OFF);
  digitalWrite(pins::drainageRelay, RELAY_OFF);

  irrigationRunning = false;
  drainRunning = false;
  }

void ledResponse(int led, int times, int durationMs) {
  pinMode(led, OUTPUT);
  for (int count = 0; count < times; count++) {
    digitalWrite(led, HIGH);
    delay(durationMs);
    digitalWrite(led, LOW);
    delay(durationMs);
    }
  }

void readSensorData() {
  long total = 0;
  for (int i = 0; i < 20; i++) {
    total += analogRead(moistureSensorPin);
    delay(10);
    }
  sensorValue = total / 20;
  if (sensorValue > 4000) {
    fault = true;
    stopPumps();
    return -1;
    }
  moisturePercent = constrain(map(sensorValue, drySensorValue, wetSensorValue, 0, 100), 0, 100);
  Serial.print(F("Moisture raw="));
  Serial.print(sensorValue);
  Serial.print(F(" percent="));
  Serial.print(moisturePercent, 1);
  Serial.println('%');
  }

void startIrrigation() {
  if (irrigationRunning || drainRunning || !coolDownComplete()) return;
  digitalWrite(pins::irrigationRelay[0], RELAY_ON);
  digitalWrite(pin::drainageRelay, RELAY_OFF);
  irrigationRunning = true;
  pumpStarted = millis();
  }

void startDrain() {
  if (irrigationRunning || drainRunning || !coolDownComplete()) return;
  digitalWrite(pins::irrigationRelay, RELAY_OFF);
  digitalWrite(pins::drainageRelay, RELAY_ON);
  drainRunning = true;
  pumpStarted = millis();
  }

void stopIrrigation() {
  digitalWrite(pins::irrigationRelay, RELAY_OFF);
  irrigationRunning = false;
  lastPumpStopped = millis();
  }

void stopDrain() {
  digitalWrite(pins::drainageRelay, RELAY_OFF);
  drainRunning = false;
  lastPumpStopped = millis();
  }
  

inline String getWifiIp(){
  return WiFi.localIP.toString();
  }

// Building body matching with ReadingIngestSerializer: moisture required; temp/humidity optional
String buildPayload(float moisture) {
  String payload = "{\"moisture\":" + String(moisture, 1) + ",";
  payload += "\"irrigation_pump\":";
  payload += irrigationRunning ? "true," : "false,";
  payload += "\"drain_pump\":";
  payload += drainRunning ? "true," : "false,";
  payload += "\"sump_water\":";
  payload += sumPHasWater() ? "true" : "false";
  payload += "}";
  return payload;
  }

void sendSensorData() {
  readSensorData();
  if (!connectWifi(credentials::wifi, credentials::wifiPassword)) {
    Serial.println(F("Skip POST: no Wi-Fi"));
    return;
    }
  HTTPClient http; //renaming the header for simplicity during function call
  String server = "http://" + getWifiIp() + credentials::server_url;
  if (!http.begin(server)) {
    Serial.println(F("HTTP begin failed — check server_url"));
    return;
    }
  http.addHeader("Content-Type", "application/json");
  http.addHeader("X-Device-ID", credentials::device_id);
  String authorization = "Bearer ";
  authorization += credentials::device_token;
  http.addHeader("Authorization", authorization);
  const String payload = buildPayload(moisturePercent);
  Serial.print(F("POST "));
  Serial.print(credentials::server_url);
  Serial.print(F(" body="));
  Serial.println(payload);
  const int statusCode = http.POST(payload);
  const String responseBody = http.getString();
  http.end();
  // api/apps/sensors/views.py ReadingListIngestView.post → 201 Created
  if (statusCode == 201) {
    ledResponse(pins::goodResponseLed[0], 1, 80);
    Serial.print(F("Ingest OK 201: "));
    Serial.println(responseBody);
    } else if (statusCode == 401) {
    ledResponse(pins::badResponseLed[0], 3, 100);
    Serial.print(F("Auth failed 401 — check device_id / device_token: "));
    Serial.println(responseBody);
    } else if (statusCode == 400) {
    ledResponse(pins::badResponseLed[0], 2, 100);
    Serial.print(F("Validation error 400: "));
    Serial.println(responseBody);
    } else {
    ledResponse(pins::badResponseLed[0], 4, 80);
    Serial.print(F("POST failed HTTP "));
    Serial.print(statusCode);
      if (statusCode < 0) {
      Serial.print(F(" ("));
      Serial.print(HTTPClient::errorToString(statusCode));
      Serial.print(')');
      }
    Serial.print(F(": "));
    Serial.println(responseBody);
    }
  }


void setup() {
  Serial.begin(115200);
  delay(200);
  pinMode(moistureSensorPin, INPUT);
  pinMode(pins::irrigationRelay, OUTPUT);
  pinMode(pins::drainageRelay, OUTPUT);
  pinMode(pins::floatPin, INPUT_PULLUP);
  stopPumps();
  analogReadResolution(12);
  Serial.println(F("Moisture sensor → /api/sensors/readings/"));
  }

void loop() {
  moisture = readSensorData();
  if (fault || moisture < 0) {
    stopPumps();
    delay(1000);
    return;
    }
  bool waterAvailable = sumPHasWater();
  if (irrigationRunning) {
    if (moisture >= IRRIGATION_OFF || millis() - pumpStarted >= MAX_IRRIGATION_TIME) {
      stopIrrigation();
      }
    } else if (drainRunning) {
    if (!waterAvailable || moisture <= DRAIN_OFF || millis() - pumpStarted >= MAX_DRAIN_TIME) {
      stopDrain();
      }
    } else if (!drainRunning && !irrigationRunning) {
    if (moisture > DRAIN_ON && waterAvailable) {
      startDrain();
      } else if (moisture < IRRIGATION_ON && millis() - lastSoak >= SOAK_TIME) {
      startIrrigation();
      }
    }
  if (millis() - lastTelementary >= TELEMENTARY_INTERVAL) {
    sendSensorData();
    lastTelementary = millis();
    }
  delay(10000);  // 10s interval
  }
