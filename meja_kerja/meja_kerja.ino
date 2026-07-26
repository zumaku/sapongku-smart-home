#include <ESP8266WiFi.h>
#include <WebSocketsServer.h>
#include <ArduinoJson.h>
#include <EEPROM.h> // 1. Tambahkan library EEPROM bawaan
#include "secrets.h"

// Inisialisasi WebSocket Server di port 81
WebSocketsServer webSocket(81);

// --- Konfigurasi Pin ---
const int sensorPin = 4;           // Pin D2 (GPIO 4) untuk DO sensor suara
const int relayPin = 5;            // Pin D1 (GPIO 5) untuk IN / Signal Relay

// --- Variabel Logika Tepukan ---
int clapCount = 0;
unsigned long lastClapTime = 0;
unsigned long maxTimeBetweenClaps = 1000; 
unsigned long minTimeBetweenClaps = 150; 

// --- Variabel State ---
bool relayState = HIGH; 
bool clapEnabled; // Nilai awal akan dibaca dari EEPROM di fungsi setup()

// --- Konfigurasi EEPROM ---
const int EEPROM_ADDR_CLAP = 0; // Alamat memori (byte ke-0) untuk menyimpan status clapEnabled

// Tambahkan variabel timer untuk broadcast state
unsigned long previousMillis = 0;
const long stateInterval = 2000; // Kirim status setiap 2 detik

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

      // 1. Eksekusi Kontrol Lampu / Relay
      if (target == "relay1") {
        if (state == "on") {
          relayState = LOW; // Nyalakan
          digitalWrite(relayPin, relayState);
          Serial.println("Lampu Meja ON (via Web)");
        } else if (state == "off") {
          relayState = HIGH; // Matikan
          digitalWrite(relayPin, relayState);
          Serial.println("Lampu Meja OFF (via Web)");
        }
      } 
      // 2. Eksekusi Kontrol Fitur Sensor Tepuk (DENGAN EEPROM)
      else if (target == "clap_sensor") {
        if (state == "on") {
          clapEnabled = true;
          
          // Simpan status AKTIF ke memori permanen
          EEPROM.write(EEPROM_ADDR_CLAP, 1); 
          EEPROM.commit(); // Wajib dipanggil pada ESP8266
          
          Serial.println("Fitur Tepuk DIAKTIFKAN & Tersimpan (via Web)");
        } else if (state == "off") {
          clapEnabled = false;
          clapCount = 0; // Reset hitungan
          
          // Simpan status NONAKTIF ke memori permanen
          EEPROM.write(EEPROM_ADDR_CLAP, 0); 
          EEPROM.commit(); // Wajib dipanggil pada ESP8266
          
          Serial.println("Fitur Tepuk DINONAKTIFKAN & Tersimpan (via Web)");
        }
      }
      break;
  }
}

// ---------------- SETUP ----------------
void setup() {
  Serial.begin(115200);
  
  // 2. Inisialisasi ruang memori EEPROM (12 bytes sudah sangat cukup untuk menyimpan data boolean)
  EEPROM.begin(12);
  
  pinMode(sensorPin, INPUT);
  pinMode(relayPin, OUTPUT);
  
  // Pastikan relay mati saat pertama kali ESP8266 dinyalakan
  digitalWrite(relayPin, relayState); 
  
  // 3. Membaca status terakhir clapEnabled dari EEPROM
  byte savedState = EEPROM.read(EEPROM_ADDR_CLAP);
  
  if (savedState == 0) {
    clapEnabled = false;
  } else {
    // Jika nilainya 1, ATAU 255 (status memori kosong saat baru dibeli), maka jadikan true
    clapEnabled = true; 
  }
  
  Serial.print("Status Sensor Tepuk dari EEPROM: ");
  Serial.println(clapEnabled ? "AKTIF" : "NONAKTIF");
  
  // Koneksi WiFi
  WiFi.mode(WIFI_STA);
  WiFi.hostname("esp8266_meja_kerja"); 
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
  
  Serial.println("Sistem Relay Suara & WebSocket Siap!");
}

// ---------------- LOOP ----------------
void loop() {
  webSocket.loop();

  // --- BROADCAST STATUS PERIODIK ---
  unsigned long currentMillis = millis();
  if (currentMillis - previousMillis >= stateInterval) {
    previousMillis = currentMillis;

    JsonDocument docOut;
    docOut["type"] = "state"; 
    docOut["clap_sensor"] = clapEnabled ? "on" : "off";
    docOut["relay1"] = (relayState == LOW) ? "on" : "off"; 

    String jsonString;
    serializeJson(docOut, jsonString);
    webSocket.broadcastTXT(jsonString); // Dorong ke server
  }

  // --- LOGIKA TEPUKAN (Hanya berjalan jika clapEnabled == true) ---
  if (clapEnabled) {
    int sensorState = digitalRead(sensorPin);
    
    if (sensorState == LOW) {
      unsigned long timeSinceLastClap = currentMillis - lastClapTime;

      if (timeSinceLastClap > minTimeBetweenClaps) {
        if (clapCount == 0) {
          clapCount = 1;
          lastClapTime = currentMillis;
          Serial.println("Tepukan 1...");
        } else if (clapCount == 1 && timeSinceLastClap <= maxTimeBetweenClaps) {
          Serial.println("Tepukan 2 Terdeteksi! Mengubah status Relay.");
          relayState = !relayState;
          digitalWrite(relayPin, relayState);
          clapCount = 0;
          lastClapTime = currentMillis;
          delay(500); 
        }
      }
    }

    if (clapCount == 1 && (currentMillis - lastClapTime) > maxTimeBetweenClaps) {
      clapCount = 0;
      Serial.println("Waktu habis, hitungan tepukan direset.");
    }
  }
}