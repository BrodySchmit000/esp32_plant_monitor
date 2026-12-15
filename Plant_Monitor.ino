#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

#include "secrets.h"

const int SENSOR_PIN = 32;
const int LED_PIN = 13;      //not needed if you don't want to use LED
const int PUMP_PIN = 27;

const int DRY = 2350;        // replace with your dry-soil reading
const int WET = 500;         // replace with your freshly-watered-soil reading
const int THRESHOLD = 30;    // below this percentage = needs water

const unsigned long PUMP_RUN_MS = 3000;     // water for 3 seconds each time
const unsigned long COOLDOWN_MS = 1800000UL;  // Cooldown for 30 minutes

const float FLOW_ML_PER_SEC = 16.666666;          // divide total amount of water pumped per cycle by 3

const bool SEND_TELEGRAM = true;            // set to false to stop messages while testing

unsigned long lastWatering = 0;
bool hasWatered = false;
int wateringCount = 0;
float totalMl = 0;

void sendTelegram(String text) {
  if (WiFi.status() != WL_CONNECTED) return;
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.begin(client, "https://api.telegram.org/bot" + String(BOT_TOKEN) + "/sendMessage");
  http.addHeader("Content-Type", "application/json");
  String body = "{\"chat_id\":\"" + String(CHAT_ID) + "\",\"text\":\"" + text + "\"}";
  int code = http.POST(body);
  Serial.print("Telegram response: ");
  Serial.println(code);
  http.end();
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  pinMode(PUMP_PIN, OUTPUT);
  digitalWrite(PUMP_PIN, LOW);   // make sure the pump starts off
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Connecting to WiFi");
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println(WiFi.status() == WL_CONNECTED ? " connected" : " failed");
}

void loop() {
  // average 16 readings to smooth out noise
  long sum = 0;
  for (int i = 0; i < 16; i++) {
    sum += analogRead(SENSOR_PIN);
    delay(5);
  }
  int raw = sum / 16;

  int percent = map(raw, DRY, WET, 0, 100);
  percent = constrain(percent, 0, 100);

  bool sensorOk = raw > 200 && raw < 3800;     // 0 or 4095 means a wiring fault
  bool needsWater = sensorOk && percent < THRESHOLD;
  digitalWrite(LED_PIN, needsWater ? HIGH : LOW);

  bool cooledDown = !hasWatered || (millis() - lastWatering >= COOLDOWN_MS);

  if (needsWater && cooledDown) {
    float mlThisRun = FLOW_ML_PER_SEC * PUMP_RUN_MS / 1000.0;

    wateringCount++;
    Serial.print("Watering #");
    Serial.print(wateringCount);
    Serial.println("...");

    digitalWrite(PUMP_PIN, HIGH);
    delay(PUMP_RUN_MS);
    digitalWrite(PUMP_PIN, LOW);

    lastWatering = millis();
    hasWatered = true;
    totalMl += mlThisRun;

    Serial.print("Pumped about ");
    Serial.print(mlThisRun, 1);
    Serial.print(" ml (total ");
    Serial.print(totalMl, 1);
    Serial.println(" ml)");

    if (SEND_TELEGRAM) {
      sendTelegram("Watering the plant.\nMoisture: " + String(percent) + "%\\nPumped: " + String(mlThisRun, 1) + " ml (total " + String(totalMl, 1) + " ml)");
    }
  }

  // status line
  bool waiting = hasWatered && (millis() - lastWatering < COOLDOWN_MS);

  Serial.print(raw);
  Serial.print("  ->  ");
  Serial.print(percent);
  Serial.print("% moisture");

  if (!sensorOk) {
    Serial.println("  ->  Sensor reading out of range, check wiring");
  } else if (needsWater && waiting) {
    unsigned long remaining = (COOLDOWN_MS - (millis() - lastWatering)) / 1000 + 1;
    Serial.print("  ->  Needs water, cooling down (");
    Serial.print(remaining);
    Serial.println(" s left)");
  } else if (needsWater) {
    Serial.println("  ->  Needs water, ready to water");
  } else {
    Serial.println("  ->  Does not need water, LED OFF");
  }

  delay(1000);
}
