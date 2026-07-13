#include <ESP8266WiFi.h>
#include <WebSocketsServer.h>
#include <ArduinoJson.h>
#include <Servo.h>
#include <DHT.h>
#include "secrets.h"

// Inisialisasi WebSocket Server di port 81
WebSocketsServer webSocket(81);

// ---------------- SENSOR DHT22 (DUA UNIT) ----------------
#define DHTPIN1 12     // D6 - Sensor DHT22 pertama
#define DHTPIN2 13     // D7 - Sensor DHT22 kedua
#define DHTTYPE DHT22

DHT dht1(DHTPIN1, DHTTYPE);
DHT dht2(DHTPIN2, DHTTYPE);

// Variabel sensor
float tempDHT22_1 = 0.0;
float humDHT22_1  = 0.0;
float tempDHT22_2 = 0.0;
float humDHT22_2  = 0.0;

// Pewaktuan non-blocking
unsigned long previousMillis = 0;
const long dhtInterval = 2000;

// ---------------- SERVO ----------------
Servo servo1;

const int pinServo1 = 4; // D2  // Lampu Dapur

// Kalibrasi Servo Dapur
const int S1_NORMAL = 88;
const int S1_ON     = 40;
const int S1_OFF    = 120;

const int pressDelay = 500;

// ---------------- WEBSOCKET EVENT HANDLER ----------------
void webSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length) {
  switch (type) {
    case WStype_DISCONNECTED:
      Serial.printf("[%u] Klien Terputus!\n", num);
      break;

    case WStype_CONNECTED:
      {
        IPAddress ip = webSocket.remoteIP(num);
        Serial.printf("[%u] Klien Terhubung dari %d.%d.%d.%d\n", num, ip[0], ip[1], ip[2], ip[3]);
        break;
      }

    case WStype_TEXT:
      Serial.printf("[%u] Pesan masuk: %s\n", num, payload);

      // Parse JSON menggunakan ArduinoJson 7
      JsonDocument doc;
      DeserializationError error = deserializeJson(doc, payload);

      if (error) {
        Serial.print("JSON Parse Gagal: ");
        Serial.println(error.f_str());
        return;
      }

      String target = doc["target"];
      String state = doc["state"];

      // Eksekusi logika servo Dapur
      if (target == "servo1") {
        if (state == "on") {
          gerakServo1_ON();
        } else if (state == "off") {
          gerakServo1_OFF();
        }
      }
      break;
  }
}

// ---------------- SETUP ----------------
void setup() {
  Serial.begin(115200);

  // Inisialisasi Sensor
  dht1.begin();
  dht2.begin();
  Serial.println("DHT22 (x2) Initialized");

  // Inisialisasi Servo
  servo1.attach(pinServo1);
  servo1.write(S1_NORMAL);

  // Koneksi WiFi
  WiFi.mode(WIFI_STA);
  WiFi.hostname("esp8266_dapur"); 
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }

  Serial.println("\nWiFi Connected");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  // Mulai WebSocket Server
  webSocket.begin();
  webSocket.onEvent(webSocketEvent);
  Serial.println("WebSocket Server Started on Port 81");
}

// ---------------- LOOP ----------------
void loop() {
  // Tangani koneksi WebSocket
  webSocket.loop();

  // Pembacaan DHT non-blocking & Push Data
  unsigned long currentMillis = millis();
  if (currentMillis - previousMillis >= dhtInterval) {
    previousMillis = currentMillis;

    // Baca sensor 1
    float newTemp1 = dht1.readTemperature();
    float newHum1  = dht1.readHumidity();
    if (!isnan(newTemp1) && !isnan(newHum1)) {
      tempDHT22_1 = newTemp1;
      humDHT22_1  = newHum1;
    }

    // Baca sensor 2
    float newTemp2 = dht2.readTemperature();
    float newHum2  = dht2.readHumidity();
    if (!isnan(newTemp2) && !isnan(newHum2)) {
      tempDHT22_2 = newTemp2;
      humDHT22_2  = newHum2;
    }

    // Susun JSON
    JsonDocument docOut;
    docOut["type"] = "sensor";

    JsonObject dhtObj1 = docOut["dht22_1"].to<JsonObject>();
    dhtObj1["temperature"] = tempDHT22_1;
    dhtObj1["humidity"] = humDHT22_1;

    JsonObject dhtObj2 = docOut["dht22_2"].to<JsonObject>();
    dhtObj2["temperature"] = tempDHT22_2;
    dhtObj2["humidity"] = humDHT22_2;

    String jsonString;
    serializeJson(docOut, jsonString);

    // Broadcast ke semua klien (Node.js)
    webSocket.broadcastTXT(jsonString);
  }
}

// ---------------- GERAKAN SERVO ----------------

void gerakServo1_ON() {
  Serial.println("Dapur ON");
  servo1.write(S1_ON);
  delay(pressDelay);
  servo1.write(S1_NORMAL);
}

void gerakServo1_OFF() {
  Serial.println("Dapur OFF");
  servo1.write(S1_OFF);
  delay(pressDelay);
  servo1.write(S1_NORMAL);
}