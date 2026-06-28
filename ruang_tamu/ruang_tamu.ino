#include <ESP8266WiFi.h>
#include <WebSocketsServer.h>
#include <ArduinoJson.h>
#include <Servo.h>
#include <DHT.h>
#include "secrets.h"

// Inisialisasi WebSocket Server di port 81
WebSocketsServer webSocket = WebSocketsServer(81);

// ---------------- SENSOR DHT22 (GANDA) ----------------
#define DHTPIN_1 12  // D6 (Sensor 1)
#define DHTTYPE_1 DHT22

#define DHTPIN_2 14      // D5 (Sensor 2)
#define DHTTYPE_2 DHT22  // Telah diubah menjadi DHT22

DHT dht1(DHTPIN_1, DHTTYPE_1);
DHT dht2(DHTPIN_2, DHTTYPE_2);

// Variabel sensor disesuaikan
float tempDHT22_1 = 0.0, humDHT22_1 = 0.0;
float tempDHT22_2 = 0.0, humDHT22_2 = 0.0;

unsigned long previousMillis = 0;
const long dhtInterval = 2000;

// ---------------- SERVO ----------------
Servo servo1;
Servo servo2;
Servo servo3;

const int pinServo1 = 4;  // D2
const int pinServo2 = 5;  // D1
const int pinServo3 = 0;  // D3

const int S1_NORMAL = 88;
const int S1_ON = 25;
const int S1_OFF = 180;
const int S2_NORMAL = 76;
const int S2_ON = 118;
const int S2_OFF = 18;
const int S3_NORMAL = 88;
const int S3_ON = 35;
const int S3_OFF = 175;
const int pressDelay = 500;

// ---------------- WEBSOCKET EVENT HANDLER ----------------
void webSocketEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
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

      // Parse JSON
      JsonDocument doc;
      DeserializationError error = deserializeJson(doc, payload);

      if (error) {
        Serial.print("JSON Parse Gagal: ");
        Serial.println(error.f_str());
        return;
      }

      String target = doc["target"];
      String state = doc["state"];

      // Eksekusi logika servo
      if (target == "servo1") {
        if (state == "on") gerakServo1_ON();
        else if (state == "off") gerakServo1_OFF();
      } else if (target == "servo2") {
        if (state == "on") gerakServo2_ON();
        else if (state == "off") gerakServo2_OFF();
      } else if (target == "servo3") {
        if (state == "on") gerakServo3_ON();
        else if (state == "off") gerakServo3_OFF();
      }
      break;
  }
}

// ---------------- SETUP ----------------
void setup() {
  Serial.begin(115200);

  // Inisialisasi kedua sensor DHT22
  dht1.begin();
  dht2.begin();

  servo1.attach(pinServo1);
  servo2.attach(pinServo2);
  servo3.attach(pinServo3);
  servo1.write(S1_NORMAL);
  servo2.write(S2_NORMAL);
  servo3.write(S3_NORMAL);

  WiFi.mode(WIFI_STA);
  WiFi.hostname("esp8266_ruang_tamu");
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
  webSocket.loop();

  unsigned long currentMillis = millis();
  if (currentMillis - previousMillis >= dhtInterval) {
    previousMillis = currentMillis;

    // Baca Sensor 1
    float newTemp1 = dht1.readTemperature();
    float newHum1 = dht1.readHumidity();
    if (!isnan(newTemp1) && !isnan(newHum1)) {
      tempDHT22_1 = newTemp1;
      humDHT22_1 = newHum1;
    }

    // Baca Sensor 2
    float newTemp2 = dht2.readTemperature();
    float newHum2 = dht2.readHumidity();
    if (!isnan(newTemp2) && !isnan(newHum2)) {
      tempDHT22_2 = newTemp2;
      humDHT22_2 = newHum2;
    }

    // Susun JSON
    JsonDocument docOut;
    docOut["type"] = "sensor";

    JsonObject dht1Obj = docOut["dht22_1"].to<JsonObject>();
    dht1Obj["temperature"] = tempDHT22_1;
    dht1Obj["humidity"] = humDHT22_1;

    JsonObject dht2Obj = docOut["dht22_2"].to<JsonObject>();
    dht2Obj["temperature"] = tempDHT22_2;
    dht2Obj["humidity"] = humDHT22_2;

    String jsonString;
    serializeJson(docOut, jsonString);

    // Push data ke klien
    webSocket.broadcastTXT(jsonString);
  }
}

// ---------------- GERAKAN SERVO ----------------
void gerakServo1_ON() {
  servo1.write(S1_ON);
  delay(pressDelay);
  servo1.write(S1_NORMAL);
}
void gerakServo1_OFF() {
  servo1.write(S1_OFF);
  delay(pressDelay);
  servo1.write(S1_NORMAL);
}
void gerakServo2_ON() {
  servo2.write(S2_ON);
  delay(pressDelay);
  servo2.write(S2_NORMAL);
}
void gerakServo2_OFF() {
  servo2.write(S2_OFF);
  delay(pressDelay);
  servo2.write(S2_NORMAL);
}
void gerakServo3_ON() {
  servo3.write(S3_ON);
  delay(pressDelay);
  servo3.write(S3_NORMAL);
}
void gerakServo3_OFF() {
  servo3.write(S3_OFF);
  delay(pressDelay);
  servo3.write(S3_NORMAL);
}