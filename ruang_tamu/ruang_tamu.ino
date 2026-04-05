#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <Servo.h>
#include "secrets.h"

ESP8266WebServer server(80);

// ---------------- SERVO ----------------
Servo servo1;
Servo servo2;
Servo servo3;

const int pinServo1 = 4; // D2  // Lampu Ruang Tamu
const int pinServo2 = 5; // D1  // Lampu Teras
const int pinServo3 = 0; // D3  // Lampu Kamar Tidur

// Servo 1
const int S1_NORMAL = 88;
const int S1_ON     = 25;
const int S1_OFF    = 180;

// Servo 2
const int S2_NORMAL = 76;
const int S2_ON     = 118;
const int S2_OFF    = 18;

// Servo 3
const int S3_NORMAL = 88;
const int S3_ON     = 35;
const int S3_OFF    = 175;

const int pressDelay = 500;

// ---------------- SETUP ----------------
void setup() {
  Serial.begin(115200);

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

  // Routes Servo 2
  server.on("/servo2/on", []() {
    gerakServo2_ON();
    server.send(200, "text/plain", "Servo 2 ON");
  });
  server.on("/servo2/off", []() {
    gerakServo2_OFF();
    server.send(200, "text/plain", "Servo 2 OFF");
  });

  // Routes Servo 3
  server.on("/servo3/on", []() {
    gerakServo3_ON();
    server.send(200, "text/plain", "Servo 3 ON");
  });
  server.on("/servo3/off", []() {
    gerakServo3_OFF();
    server.send(200, "text/plain", "Servo 3 OFF");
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