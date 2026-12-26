// Viewer MAC address reader — Waveshare ESP32-S3-Touch-AMOLED-1.75C
// Flash AFTER 01_HelloWorld works. Open Serial Monitor at 115200 baud.
// Copy the printed address into the pod firmware as the ESP-NOW peer.

#include <WiFi.h>

void setup() {
  Serial.begin(115200);
  delay(1000);

  WiFi.mode(WIFI_STA);  // Station mode: this is the MAC ESP-NOW uses
  WiFi.disconnect();

  Serial.println();
  Serial.println("=== Viewer MAC address ===");
  Serial.print("STA MAC: ");
  Serial.println(WiFi.macAddress());
  Serial.println("Copy that exact address for the pod peer.");
}

void loop() {
  // Re-print every 2 seconds so you cannot miss it if the monitor opens late.
  Serial.print("STA MAC: ");
  Serial.println(WiFi.macAddress());
  delay(2000);
}
