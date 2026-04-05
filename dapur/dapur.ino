#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <Servo.h>
#include "secrets.h"

ESP8266WebServer server(80);

// ---------------- SERVO ----------------
Servo servo1;

const int pinServo1 = 4; // D2  // Lampu dapur

// Servo 1
const int S1_NORMAL = 88;
const int S1_ON     = 40;
const int S1_OFF    = 120;

const int pressDelay = 500;

// ---------------- SETUP ----------------
void setup() {
  Serial.begin(115200);

  servo1.attach(pinServo1);

  servo1.write(S1_NORMAL);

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

  // -------- ROUTES --------
  // Routes Servo 1
  server.on("/servo1/on", []() {
    gerakServo1_ON();
    server.send(200, "text/plain", "Servo 1 ON");
  });
  server.on("/servo1/off", []() {
    gerakServo1_OFF();
    server.send(200, "text/plain", "Servo 1 OFF");
  });

  server.on("/status", []() {
    server.send(200, "application/json",
      "{ \"status\": \"ok\", \"ip\": \"" + WiFi.localIP().toString() + "\" }"
    );
  });

  server.begin();
  Serial.println("HTTP Server Started");
}

// ---------------- LOOP ----------------
void loop() {
  server.handleClient();
}

// ---------------- GERAKAN SERVO ----------------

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
