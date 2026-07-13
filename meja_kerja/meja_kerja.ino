// --- Konfigurasi Pin ---
const int sensorPin = 4;           // Pin D2 (GPIO 4) yang terhubung ke DO sensor suara
const int relayPin = 5;     // Pin yang terhubung ke pin IN / Signal Relay

// --- Variabel Logika Tepukan ---
int clapCount = 0;
unsigned long lastClapTime = 0;
unsigned long maxTimeBetweenClaps = 600; // Maksimal 600ms antara tepukan 1 & 2
unsigned long minTimeBetweenClaps = 150; // Minimal 150ms (mencegah pantulan suara dihitung 2 kali)

// Variabel untuk menyimpan status relay (LOW = Mati, HIGH = Menyala)
bool relayState = HIGH; 

void setup() {
  Serial.begin(115200);
  
  pinMode(sensorPin, INPUT);
  pinMode(relayPin, OUTPUT);
  
  // Pastikan relay mati saat pertama kali ESP8266 dinyalakan
  digitalWrite(relayPin, relayState); 
  
  Serial.println("Sistem Relay Suara Siap!");
}

void loop() {
  // Membaca status sensor suara
  int sensorState = digitalRead(sensorPin);

  // Modul LM393 biasanya LOW saat mendeteksi suara keras
  if (sensorState == LOW) {
    unsigned long currentTime = millis();
    unsigned long timeSinceLastClap = currentTime - lastClapTime;

    // Debounce: Abaikan suara jika terlalu cepat dari tepukan sebelumnya
    if (timeSinceLastClap > minTimeBetweenClaps) {
      
      if (clapCount == 0) {
        // --- Mendeteksi Tepukan Pertama ---
        clapCount = 1;
        lastClapTime = currentTime;
        Serial.println("Tepukan 1...");
        
      } else if (clapCount == 1 && timeSinceLastClap <= maxTimeBetweenClaps) {
        // --- Mendeteksi Tepukan Kedua ---
        Serial.println("Tepukan 2 Terdeteksi! Mengubah status Relay.");
        
        // Ubah status relay (jika LOW jadi HIGH, jika HIGH jadi LOW)
        relayState = !relayState;
        digitalWrite(relayPin, relayState);
        
        // Reset hitungan untuk tepukan berikutnya
        clapCount = 0;
        lastClapTime = currentTime;
        
        // Jeda sementara agar suara cetik relay/tepukan tidak memicu sensor lagi
        delay(500); 
      }
    }
  }

  // Jika waktu antara tepukan pertama dan kedua terlalu lama, reset hitungan
  if (clapCount == 1 && (millis() - lastClapTime) > maxTimeBetweenClaps) {
    clapCount = 0;
    Serial.println("Waktu habis, hitungan tepukan direset.");
  }
}