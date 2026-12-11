#include <Arduino.h>
#include <SPI.h>
#include <MFRC522.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "secrets.h"

#define SS_PIN  5
#define RST_PIN 22

MFRC522 rfid(SS_PIN, RST_PIN);

String lastUid = "";
unsigned long lastScanTime = 0;
const unsigned long DEBOUNCE_DELAY = 5000; // Jeda 5 detik untuk 1 gate

void connectWiFi() {
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Menghubungkan ke Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi Terhubung! IP ESP32: " + WiFi.localIP().toString());
}

void sendScanData(String uid) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi terputus, menghubungkan ulang...");
    connectWiFi();
  }

  HTTPClient http;
  http.begin(SERVER_URL);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("Accept", "application/json");

 JsonDocument doc;
  doc["device_id"] = DEVICE_ID;
  doc["rfid_uid"] = uid;

  String requestBody;
  serializeJson(doc, requestBody);

  Serial.println("Mengirim payload: " + requestBody);
  int httpResponseCode = http.POST(requestBody);

  if (httpResponseCode > 0) {
    String response = http.getString();
    Serial.println("HTTP Code: " + String(httpResponseCode));
    Serial.println("Respons Laravel: " + response);
  } else {
    Serial.println("Gagal kirim request. Error: " + http.errorToString(httpResponseCode));
  }

  http.end();
}

void setup() {
  Serial.begin(115200);
  SPI.begin();
  rfid.PCD_Init();
  connectWiFi();
  Serial.println("Sistem W-Track Siap! Tempelkan tag RFID...");
}

void loop() {
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) {
    return;
  }

  String currentUid = "";
  for (byte i = 0; i < rfid.uid.size; i++) {
    if (rfid.uid.uidByte[i] < 0x10) currentUid += "0";
    currentUid += String(rfid.uid.uidByte[i], HEX);
  }
  currentUid.toUpperCase();

  unsigned long currentTime = millis();
  if (currentUid == lastUid && (currentTime - lastScanTime) < DEBOUNCE_DELAY) {
    rfid.PICC_HaltA();
    rfid.PCD_StopCrypto1();
    return;
  }

  lastUid = currentUid;
  lastScanTime = currentTime;

  Serial.println("\n--- Scan Baru ---");
  Serial.println("UID: " + currentUid);
  sendScanData(currentUid);

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}
