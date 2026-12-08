#include <MyLD2410.h>

#define RX_PIN  18  // ESP32 RX2 -> LD2410C TX
#define TX_PIN  19  // ESP32 TX2 -> LD2410C RX
#define LED_PIN 2   // LED

MyLD2410 radar(Serial2);
uint32_t lastPrint = 0;

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  // Az LD2410C gyári sebessége 256000 baud (ha nem megy, próbáld 115200-zal)
  Serial2.begin(256000, SERIAL_8N1, RX_PIN, TX_PIN);
  delay(500);

  if (radar.begin()) {
    Serial.println("MyLD2410 UART kapcsolat OK!");
  } else {
    Serial.println("Hiba: LD2410C nem valaszol az UART porton!");
  }
}

void loop() {
  // A MyLD2410 könyvtárban a check() olvassa és dolgozza fel a bejövő adatkeretet
  if (radar.check() == MyLD2410::Response::DATA) {
    bool presence = radar.presenceDetected();
    digitalWrite(LED_PIN, presence ? HIGH : LOW);

    // 500 ms-onként JSON-t küldünk a soros portra (Node-RED számára)
    if (millis() - lastPrint >= 500) {
      lastPrint = millis();

      Serial.print("{\"presence\":");
      Serial.print(presence ? "true" : "false");
      Serial.print(",\"moving\":");
      Serial.print(radar.movingTargetDetected() ? "true" : "false");
      Serial.print(",\"moving_cm\":");
      Serial.print(radar.movingTargetDistance());
      Serial.print(",\"stationary\":");
      Serial.print(radar.stationaryTargetDetected() ? "true" : "false");
      Serial.print(",\"stationary_cm\":");
      Serial.print(radar.stationaryTargetDistance());
      Serial.println("}");
    }
  }
}