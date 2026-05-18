/*
 * ============================================================
 * PROJECT IoT — Sistem Monitoring Suhu & Kelembaban
 * Mikrokontroler : ESP32
 * Sensor         : DHT22
 * Aktuator       : LED Hijau, LED Merah, Buzzer
 * Cloud          : ThingSpeak
 * Simulator      : Wokwi (VS Code)
 * ============================================================
 */

#include <Arduino.h>
#include <WiFi.h>
#include <DHT.h>
#include "ThingSpeak.h"

// =====================
// KONFIGURASI WIFI
// =====================
const char* ssid     = "Wokwi-GUEST";
const char* password = "";

// =====================
// KONFIGURASI THINGSPEAK
// =====================
unsigned long channelID = 0; // Ganti jika sudah punya channel
const char* writeAPIKey = "H1TUQO4KIO1838EY";

// =====================
// KONFIGURASI PIN
// =====================
#define DHTPIN           15
#define DHTTYPE          DHT22

#define PIN_LED_HIJAU    2
#define PIN_LED_MERAH    4
#define PIN_BUZZER       5

// =====================
// THRESHOLD
// =====================
#define BATAS_SUHU         35.0
#define BATAS_KELEMBABAN   80.0

// =====================
// INISIALISASI
// =====================
DHT dht(DHTPIN, DHTTYPE);
WiFiClient client;

// =====================
// VARIABEL GLOBAL
// =====================
float suhu = 0.0;
float kelembaban = 0.0;

unsigned long lastSendTime = 0;
const unsigned long sendInterval = 15000;

// =====================
// DEKLARASI FUNGSI
// =====================
void koneksiWiFi();
void bacaSensor();
void kontrolAktuator();
void printSerialMonitor();
void kirimThingSpeak();

// ============================================================
// SETUP
// ============================================================
void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("======================================");
  Serial.println(" IoT Monitoring Suhu & Kelembaban");
  Serial.println(" ESP32 + DHT22 + Wokwi");
  Serial.println("======================================");

  // Setup pin output
  pinMode(PIN_LED_HIJAU, OUTPUT);
  pinMode(PIN_LED_MERAH, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);

  // Matikan semua aktuator saat awal
  digitalWrite(PIN_LED_HIJAU, LOW);
  digitalWrite(PIN_LED_MERAH, LOW);
  noTone(PIN_BUZZER);

  // Start sensor
  dht.begin();
  Serial.println("[INFO] DHT22 siap");

  // Koneksi WiFi
  koneksiWiFi();

  // Start ThingSpeak
  ThingSpeak.begin(client);

  Serial.println("[INFO] Sistem berjalan...\n");
}

// ============================================================
// LOOP
// ============================================================
void loop() {

  // 1. Baca sensor
  bacaSensor();

  // 2. Kontrol aktuator
  kontrolAktuator();

  // 3. Tampilkan serial monitor
  printSerialMonitor();

  // 4. Kirim ke ThingSpeak tiap 15 detik
  if (millis() - lastSendTime >= sendInterval) {
    kirimThingSpeak();
    lastSendTime = millis();
  }

  delay(2000);
}

// ============================================================
// KONEKSI WIFI
// ============================================================
void koneksiWiFi() {

  Serial.print("[WiFi] Menghubungkan ke ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  int percobaan = 0;

  while (WiFi.status() != WL_CONNECTED && percobaan < 20) {
    delay(500);
    Serial.print(".");
    percobaan++;
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("[WiFi] Berhasil terhubung!");
    Serial.print("[WiFi] IP Address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("[WiFi] Gagal terhubung");
  }
}

// ============================================================
// BACA SENSOR DHT22
// ============================================================
void bacaSensor() {

  float t = dht.readTemperature();
  float h = dht.readHumidity();

  // Validasi pembacaan sensor
  if (isnan(t) || isnan(h)) {
    Serial.println("[ERROR] Gagal membaca sensor DHT22");
    return;
  }

  suhu = t;
  kelembaban = h;
}

// ============================================================
// KONTROL LED & BUZZER
// ============================================================
void kontrolAktuator() {

  bool kondisiBahaya =
    (suhu > BATAS_SUHU) ||
    (kelembaban > BATAS_KELEMBABAN);

  // =====================
  // KONDISI BAHAYA
  // =====================
  if (kondisiBahaya) {

    digitalWrite(PIN_LED_HIJAU, LOW);
    digitalWrite(PIN_LED_MERAH, HIGH);

    tone(PIN_BUZZER, 1000);
    delay(150);
    noTone(PIN_BUZZER);

  }

  // =====================
  // KONDISI NORMAL
  // =====================
  else {

    digitalWrite(PIN_LED_HIJAU, HIGH);
    digitalWrite(PIN_LED_MERAH, LOW);

    noTone(PIN_BUZZER);
  }
}

// ============================================================
// SERIAL MONITOR
// ============================================================
void printSerialMonitor() {

  Serial.println("----------------------------------");

  Serial.print("Suhu       : ");
  Serial.print(suhu);
  Serial.println(" °C");

  Serial.print("Kelembaban : ");
  Serial.print(kelembaban);
  Serial.println(" %");

  if (suhu > BATAS_SUHU || kelembaban > BATAS_KELEMBABAN) {
    Serial.println("STATUS : BAHAYA");
  } else {
    Serial.println("STATUS : NORMAL");
  }

  Serial.print("Uptime : ");
  Serial.print(millis() / 1000);
  Serial.println(" detik");

  Serial.println("----------------------------------\n");
}

// ============================================================
// THINGSPEAK
// ============================================================
void kirimThingSpeak() {

  // Jika channel masih 0
  if (channelID == 3386590) {
    Serial.println("[ThingSpeak] Mode simulasi lokal");
    return;
  }

  // Jika WiFi terputus
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[ThingSpeak] WiFi terputus");
    return;
  }

  ThingSpeak.setField(1, suhu);
  ThingSpeak.setField(2, kelembaban);

  int statusSistem =
    (suhu <= BATAS_SUHU &&
     kelembaban <= BATAS_KELEMBABAN) ? 1 : 0;

  ThingSpeak.setField(3, statusSistem);

  int httpCode =
    ThingSpeak.writeFields(channelID, writeAPIKey);

  if (httpCode == 200) {
    Serial.println("[ThingSpeak] Data berhasil dikirim");
  } else {
    Serial.print("[ThingSpeak] Error HTTP: ");
    Serial.println(httpCode);
  }
}