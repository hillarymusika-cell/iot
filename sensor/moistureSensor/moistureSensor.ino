#include <WiFi.h>
#include <HTTPClient.h>
#include "credentials.h"
#include "pins.h"

namespace {

constexpr int IRRIGATION_ON_PERCENT = 30;
constexpr int IRRIGATION_OFF_PERCENT = 60;
constexpr int DRAIN_ON_PERCENT = 85;
constexpr int DRAIN_OFF_PERCENT = 75;

constexpr unsigned long MAX_IRRIGATION_TIME = 30000UL;
constexpr unsigned long MAX_DRAIN_TIME = 60000UL;
constexpr unsigned long SOAK_TIME = 60000UL;
constexpr unsigned long COOL_DOWN = 30000UL;
constexpr unsigned long TELEMETRY_INTERVAL = 15000UL;

constexpr int SENSOR_SAMPLE_COUNT = 20;
constexpr int DRY_SENSOR_VALUE = 4095;
constexpr int WET_SENSOR_VALUE = 700;
constexpr int RELAY_ON = LOW;
constexpr int RELAY_OFF = HIGH;

bool irrigationRunning = false;
bool drainRunning = false;

unsigned long pumpStartedAt = 0;
unsigned long lastPumpStoppedAt = 0;
unsigned long lastTelemetryAt = 0;
unsigned long lastSoakAt = 0;

int sensorValue = 0;
float moisturePercent = 0.0f;

void ledResponse(int led, int times, int durationMs) {
  for (int count = 0; count < times; ++count) {
    digitalWrite(led, HIGH);
    delay(durationMs);
    digitalWrite(led, LOW);
    delay(durationMs);
  }
}

bool connectWifi() {
  if (WiFi.status() == WL_CONNECTED) {
    return true;
  }

  if (irrigationRunning || drainRunning) {
    Serial.println(F("Wi-Fi unavailable while pumping; telemetry deferred"));
    return false;
  }

  Serial.println(F("Connecting to Wi-Fi..."));
  WiFi.mode(WIFI_STA);
  WiFi.begin(credentials::wifi, credentials::wifiPassword);

  for (int attempt = 0; attempt < 20 && WiFi.status() != WL_CONNECTED; ++attempt) {
    delay(250);
  }

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println(F("Wi-Fi connection failed; check SSID and password"));
    ledResponse(pins::faultLed, 2, 100);
    return false;
  }

  Serial.print(F("Wi-Fi connected; device IP="));
  Serial.println(WiFi.localIP());
  ledResponse(pins::statusLed, 2, 100);
  return true;
}

bool sumpHasWater() {
  return digitalRead(pins::floatSwitch) == LOW;
}

bool coolDownComplete() {
  return millis() - lastPumpStoppedAt >= COOL_DOWN;
}

void stopPumps() {
  const bool pumpWasRunning = irrigationRunning || drainRunning;
  digitalWrite(pins::irrigationRelay, RELAY_OFF);
  digitalWrite(pins::drainageRelay, RELAY_OFF);
  irrigationRunning = false;
  drainRunning = false;

  if (pumpWasRunning) {
    lastPumpStoppedAt = millis();
  }
}

void stopIrrigation() {
  digitalWrite(pins::irrigationRelay, RELAY_OFF);
  irrigationRunning = false;
  lastPumpStoppedAt = millis();
  lastSoakAt = lastPumpStoppedAt;
}

void stopDrain() {
  digitalWrite(pins::drainageRelay, RELAY_OFF);
  drainRunning = false;
  lastPumpStoppedAt = millis();
}

void readSensorData() {
  long total = 0;
  for (int sample = 0; sample < SENSOR_SAMPLE_COUNT; ++sample) {
    total += analogRead(pins::moistureSensor);
    delay(10);
  }

  sensorValue = static_cast<int>((total + SENSOR_SAMPLE_COUNT / 2) / SENSOR_SAMPLE_COUNT);
  const float moistureFraction =
      static_cast<float>(DRY_SENSOR_VALUE - sensorValue) /
      static_cast<float>(DRY_SENSOR_VALUE - WET_SENSOR_VALUE);
  moisturePercent = constrain(moistureFraction * 100.0f, 0.0f, 100.0f);

  Serial.print(F("Moisture raw="));
  Serial.print(sensorValue);
  Serial.print(F(" percent="));
  Serial.print(moisturePercent, 1);
  Serial.println('%');
}

void startIrrigation() {
  if (irrigationRunning || drainRunning || !coolDownComplete()) {
    return;
  }

  digitalWrite(pins::drainageRelay, RELAY_OFF);
  digitalWrite(pins::irrigationRelay, RELAY_ON);
  irrigationRunning = true;
  pumpStartedAt = millis();
}

void startDrain() {
  if (irrigationRunning || drainRunning || !coolDownComplete() || !sumpHasWater()) {
    return;
  }

  digitalWrite(pins::irrigationRelay, RELAY_OFF);
  digitalWrite(pins::drainageRelay, RELAY_ON);
  drainRunning = true;
  pumpStartedAt = millis();
}

String buildPayload(bool waterAvailable) {
  String payload;
  payload.reserve(120);
  payload += F("{\"moisture\":");
  payload += String(moisturePercent, 1);
  payload += F(",\"irrigation_pump\":");
  payload += irrigationRunning ? F("true") : F("false");
  payload += F(",\"drain_pump\":");
  payload += drainRunning ? F("true") : F("false");
  payload += F(",\"sump_water\":");
  payload += waterAvailable ? F("true}") : F("false}");
  return payload;
}

bool sendSensorData(bool waterAvailable) {
  if (!connectWifi()) {
    Serial.println(F("Skipping telemetry POST"));
    return false;
  }

  const String server = credentials::server_url;
  HTTPClient http;
  bool httpStarted = false;
  if (server.startsWith("https://")) {
#if defined(API_SERVER_ROOT_CA)
    httpStarted = http.begin(server, API_SERVER_ROOT_CA);
#else
    Serial.println(F("HTTPS requires API_SERVER_ROOT_CA in credentials.h"));
    return false;
#endif
  } else if (server.startsWith("http://")) {
    httpStarted = http.begin(server);
  } else {
    Serial.println(F("Invalid server_url: use a complete http:// or https:// API URL"));
    return false;
  }

  if (!httpStarted) {
    Serial.println(F("HTTP setup failed; check server_url"));
    return false;
  }

  http.setConnectTimeout(1500);
  http.setTimeout(1500);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("X-Device-ID", credentials::device_id);
  String authorization = F("Bearer ");
  authorization += credentials::device_token;
  http.addHeader("Authorization", authorization);

  const String payload = buildPayload(waterAvailable);
  Serial.print(F("POST "));
  Serial.print(server);
  Serial.print(F(" body="));
  Serial.println(payload);

  const int statusCode = http.POST(payload);
  String responseBody;
  if (statusCode > 0) {
    responseBody = http.getString();
  }
  http.end();

  if (statusCode == 201) {
    Serial.print(F("Telemetry accepted: "));
    Serial.println(responseBody);
    ledResponse(pins::statusLed, 1, 80);
    return true;
  }

  Serial.print(F("Telemetry POST failed, HTTP "));
  Serial.print(statusCode);
  if (statusCode < 0) {
    Serial.print(F(" ("));
    Serial.print(HTTPClient::errorToString(statusCode));
    Serial.print(')');
  }
  Serial.print(F(": "));
  Serial.println(responseBody);
  ledResponse(pins::faultLed, 2, 100);
  return false;
}

void initializePins() {
  digitalWrite(pins::irrigationRelay, RELAY_OFF);
  digitalWrite(pins::drainageRelay, RELAY_OFF);
  pinMode(pins::irrigationRelay, OUTPUT);
  pinMode(pins::drainageRelay, OUTPUT);

  pinMode(pins::moistureSensor, INPUT);
  pinMode(pins::floatSwitch, INPUT_PULLUP);
  pinMode(pins::statusLed, OUTPUT);
  pinMode(pins::faultLed, OUTPUT);
  digitalWrite(pins::statusLed, LOW);
  digitalWrite(pins::faultLed, LOW);
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(200);
  initializePins();
  stopPumps();
  lastPumpStoppedAt = millis();
  analogReadResolution(12);
  Serial.println(F("Moisture sensor ready; API path: /api/sensors/readings/"));
}

void loop() {
  readSensorData();

  const unsigned long now = millis();
  const bool waterAvailable = sumpHasWater();

  if (irrigationRunning) {
    if (moisturePercent >= IRRIGATION_OFF_PERCENT ||
        now - pumpStartedAt >= MAX_IRRIGATION_TIME) {
      stopIrrigation();
    }
  } else if (drainRunning) {
    if (!waterAvailable || moisturePercent <= DRAIN_OFF_PERCENT ||
        now - pumpStartedAt >= MAX_DRAIN_TIME) {
      stopDrain();
    }
  } else if (moisturePercent > DRAIN_ON_PERCENT && waterAvailable) {
    startDrain();
  } else if (moisturePercent < IRRIGATION_ON_PERCENT &&
             now - lastSoakAt >= SOAK_TIME) {
    startIrrigation();
  }

  if (now - lastTelemetryAt >= TELEMETRY_INTERVAL) {
    sendSensorData(waterAvailable);
    lastTelemetryAt = millis();
  }

  delay(1000);
}
