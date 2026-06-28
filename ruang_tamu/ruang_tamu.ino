#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <Servo.h>
#include <DHT.h>
#include "secrets.h"

ESP8266WebServer server(80);

// ---------------- SENSOR DHT22 ----------------
#define DHTPIN1 12      // D6 (GPIO12) untuk DHT22
#define DHTTYPE1 DHT22  

#define DHTPIN2 14      // D5 (GPIO14) untuk DHT22
#define DHTTYPE2 DHT22  

// Instansiasi dua objek DHT yang berbeda
DHT dht1(DHTPIN1, DHTTYPE1);
DHT dht2(DHTPIN2, DHTTYPE2);

// Variabel global untuk menyimpan nilai terakhir dari kedua sensor
float tempDHT1 = 0.0;
float humDHT1 = 0.0;

float tempDHT2 = 0.0;
float humDHT2 = 0.0;

// Pewaktuan non-blocking (keduanya bisa menggunakan satu timer)
unsigned long previousMillis = 0;
const long dhtInterval = 2000; 

// ---------------- SERVO ----------------
Servo servo1;
Servo servo2;
Servo servo3;

const int pinServo1 = 4; // D2
const int pinServo2 = 5; // D1
const int pinServo3 = 0; // D3

// [Konfigurasi Servo Tetap Sama]
const int S1_NORMAL = 88; const int S1_ON = 25; const int S1_OFF = 180;
const int S2_NORMAL = 76; const int S2_ON = 118; const int S2_OFF = 18;
const int S3_NORMAL = 88; const int S3_ON = 35; const int S3_OFF = 175;
const int pressDelay = 500;

// ---------------- SETUP ----------------
void setup() {
  Serial.begin(115200);

  // Inisialisasi kedua sensor
  dht1.begin();
  dht2.begin();
  Serial.println("DHT22 & DHT11 Initialized");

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

  // -------- ROUTES SERVO --------
  server.on("/servo1/on", []() { gerakServo1_ON(); server.send(200, "text/plain", "Servo 1 ON"); });
  server.on("/servo1/off", []() { gerakServo1_OFF(); server.send(200, "text/plain", "Servo 1 OFF"); });
  server.on("/servo2/on", []() { gerakServo2_ON(); server.send(200, "text/plain", "Servo 2 ON"); });
  server.on("/servo2/off", []() { gerakServo2_OFF(); server.send(200, "text/plain", "Servo 2 OFF"); });
  server.on("/servo3/on", []() { gerakServo3_ON(); server.send(200, "text/plain", "Servo 3 ON"); });
  server.on("/servo3/off", []() { gerakServo3_OFF(); server.send(200, "text/plain", "Servo 3 OFF"); });

  // -------- ROUTES SENSOR --------
  server.on("/sensor", []() {
    String json = "{";
    json += "\"dht22_1\": {\"temperature\": " + String(tempDHT1) + ", \"humidity\": " + String(humDHT1) + "}, ";
    json += "\"dht22_2\": {\"temperature\": " + String(tempDHT2) + ", \"humidity\": " + String(humDHT2) + "}";
    json += "}";
    
    server.send(200, "application/json", json);
  });

  server.begin();
  Serial.println("HTTP Server Started");
}

// ---------------- LOOP ----------------
void loop() {
  server.handleClient();

  unsigned long currentMillis = millis();
  if (currentMillis - previousMillis >= dhtInterval) {
    previousMillis = currentMillis;

    // Baca DHT22
    float newTemp1 = dht1.readTemperature();
    float newHum1 = dht1.readHumidity();
    if (!isnan(newTemp1) && !isnan(newHum1)) {
      tempDHT1 = newTemp1;
      humDHT1 = newHum1;

      Serial.print("Temperatur DHT1: ");
      Serial.print(tempDHT1);
      Serial.print(". Humiditi DHT1: ");
      Serial.print(humDHT1);
      Serial.println(".");
    }

    // Baca DHT22
    float newTemp2 = dht2.readTemperature();
    float newHum2 = dht2.readHumidity();
    if (!isnan(newTemp2) && !isnan(newHum2)) {
      tempDHT2 = newTemp2;
      humDHT2 = newHum2;

      Serial.print("Temperatur DHT2: ");
      Serial.print(tempDHT2);
      Serial.print(". Humiditi DHT2: ");
      Serial.print(humDHT2);
      Serial.println(".");
    }
  }
}

// ---------------- GERAKAN SERVO ----------------
// [Fungsi gerakServo1_ON hingga gerakServo3_OFF tetap sama seperti sebelumnya]
void gerakServo1_ON() {
  Serial.println("Servo 1 ON");
  servo1.write(S1_ON);
  delay(pressDelay);
  servo1.write(S1_NORMAL);
}

void gerakServo1_OFF() {
  Serial.println("Servo 1 OFF");
  servo1.write(S1_OFF);
  delay(pressDelay);
  servo1.write(S1_NORMAL);
}

void gerakServo2_ON() {
  Serial.println("Servo 2 ON");
  servo2.write(S2_ON);
  delay(pressDelay);
  servo2.write(S2_NORMAL);
}

void gerakServo2_OFF() {
  Serial.println("Servo 2 OFF");
  servo2.write(S2_OFF);
  delay(pressDelay);
  servo2.write(S2_NORMAL);
}

void gerakServo3_ON() {
  Serial.println("Servo 3 ON");
  servo3.write(S3_ON);
  delay(pressDelay);
  servo3.write(S3_NORMAL);
}

void gerakServo3_OFF() {
  Serial.println("Servo 3 OFF");
  servo3.write(S3_OFF);
  delay(pressDelay);
  servo3.write(S3_NORMAL);
}