/*
 * ESP32 weather logger
 * Logs a BME280 to flash once a minute, whether or not anyone is watching.
 * Opening the page sets the clock, so rows carry real times without internet.
 */
#include <WiFi.h>
#include <Wire.h>
#include <LittleFS.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include <Adafruit_BME280.h>
#include <time.h>
#include "page.h"

const char *AP_SSID = "Weather-ESP32";
const char *AP_PASSWORD = "change-me-123";  // 8 characters or more

constexpr uint32_t SAMPLE_MS = 2000;
constexpr uint32_t LOG_MS = 60000;
constexpr size_t MAX_LOG_BYTES = 512 * 1024;  // about a week, then the log rolls over
constexpr uint8_t HISTORY = 60;
const char *LOG_FILE = "/log.csv", *OLD_LOG_FILE = "/log.old.csv";
const char *CSV_HEADER = "time,uptime_s,temperature_c,humidity_pct,pressure_hpa";

Adafruit_BME280 bme;
AsyncWebServer server(80);
bool sensorFound = false;
float temperature = NAN, humidity = NAN, pressure = NAN;
float history[HISTORY];
uint8_t historyCount = 0;
size_t logBytes = 0;
volatile uint32_t clockOffset = 0;  // local time in seconds minus uptime, 0 until a browser sets it
volatile bool clearRequested = false;

bool findSensor() {
  return bme.begin(0x76) || bme.begin(0x77);
}

void appendLog() {
  if (logBytes > MAX_LOG_BYTES) {
    LittleFS.remove(OLD_LOG_FILE);
    LittleFS.rename(LOG_FILE, OLD_LOG_FILE);
  }
  File file = LittleFS.open(LOG_FILE, FILE_APPEND);
  if (!file) {
    Serial.println("Could not open the log file.");
    return;
  }
  if (file.size() == 0) file.println(CSV_HEADER);

  const uint32_t uptime = millis() / 1000;
  char stamp[20] = "";
  if (clockOffset) {
    const time_t now = clockOffset + uptime;
    struct tm parts;
    gmtime_r(&now, &parts);
    strftime(stamp, sizeof(stamp), "%Y-%m-%dT%H:%M:%S", &parts);
  }
  file.printf("%s,%lu,%.2f,%.1f,%.1f\n", stamp, (unsigned long)uptime, temperature, humidity, pressure);
  logBytes = file.size();
  file.close();
}

void remember(float value) {
  if (historyCount == HISTORY) memmove(history, history + 1, (HISTORY - 1) * sizeof(float));
  else historyCount++;
  history[historyCount - 1] = value;
}

void setup() {
  Serial.begin(115200);
  if (!LittleFS.begin(true)) Serial.println("Flash storage failed to start. Nothing will be logged.");
  if (LittleFS.exists(LOG_FILE)) logBytes = LittleFS.open(LOG_FILE, FILE_READ).size();

  WiFi.softAP(AP_SSID, AP_PASSWORD);
  Serial.printf("Join Wi-Fi \"%s\" and open http://%s\n", AP_SSID, WiFi.softAPIP().toString().c_str());

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(200, "text/html", PAGE);
  });
  server.on("/api/state", HTTP_GET, [](AsyncWebServerRequest *request) {
    JsonDocument doc;
    doc["sensor"] = sensorFound;
    doc["temperature"] = temperature;
    doc["humidity"] = humidity;
    doc["pressure"] = pressure;
    doc["logBytes"] = logBytes;
    JsonArray points = doc["history"].to<JsonArray>();
    for (uint8_t i = 0; i < historyCount; i++) points.add(serialized(String(history[i], 1)));
    String body;
    serializeJson(doc, body);
    request->send(200, "application/json", body);
  });
  server.on("/download", HTTP_GET, [](AsyncWebServerRequest *request) {
    if (LittleFS.exists(LOG_FILE)) request->send(LittleFS, LOG_FILE, "text/csv", true);
    else request->send(404, "text/plain", "Nothing has been logged yet.");
  });
  server.on("/api/clear", HTTP_POST, [](AsyncWebServerRequest *request) {
    clearRequested = true;
    request->send(200, "text/plain", "Log cleared.");
  });
  server.on("/api/clock", HTTP_POST, [](AsyncWebServerRequest *request) {
    const long epoch = request->hasParam("epoch", true) ? request->getParam("epoch", true)->value().toInt() : 0;
    if (epoch < 1700000000L) {
      request->send(400, "text/plain", "That time does not look right.");
      return;
    }
    clockOffset = epoch - millis() / 1000;
    request->send(200, "text/plain", "Clock set.");
  });
  server.begin();
}

void loop() {
  static uint32_t lastSample = -SAMPLE_MS, lastLog = 0;
  if (millis() - lastSample >= SAMPLE_MS) {
    lastSample = millis();
    if (!sensorFound) sensorFound = findSensor();
    if (sensorFound) {
      temperature = bme.readTemperature();
      humidity = bme.readHumidity();
      pressure = bme.readPressure() / 100.0f;
      if (isnan(temperature)) sensorFound = false;  // unplugged: look for it again next time
    } else {
      temperature = humidity = pressure = NAN;
    }
  }
  if (clearRequested) {
    clearRequested = false;
    LittleFS.remove(LOG_FILE);
    LittleFS.remove(OLD_LOG_FILE);
    logBytes = historyCount = 0;
  }
  if (millis() - lastLog >= LOG_MS) {
    lastLog = millis();
    if (!isnan(temperature)) {
      appendLog();
      remember(temperature);
    }
  }
  delay(20);
}
