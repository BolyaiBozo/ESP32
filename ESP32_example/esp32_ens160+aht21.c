#include <Wire.h>
#include <Adafruit_AHTX0.h>
#include <ScioSense_ENS160.h>

#define SDA_PIN 21
#define SCL_PIN 22

// Kalibrációs eltolás az ENS160 önmelegedésének kompenzálására
const float TEMP_OFFSET = -4.5;

Adafruit_AHTX0 aht;
ScioSense_ENS160 ens160(ENS160_I2CADDR_1); // 0x53 cím

bool ahtOk = false, ensOk = false;
uint32_t lastRead = 0;

void setup() {
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN);
  delay(500);

  ahtOk = aht.begin();
  if (ens160.begin()) {
    ensOk = ens160.setMode(ENS160_OPMODE_STD);
  }

  Serial.print("{\"status\":\"init\",\"aht21\":");
  Serial.print(ahtOk);
  Serial.print(",\"ens160\":");
  Serial.print(ensOk);
  Serial.println("}");
}

void loop() {
  if (millis() - lastRead < 2000) return;
  lastRead = millis();

  // 1. AHT21 kiolvasása (0x38)
  float ahtTemp = NAN, ahtHum = NAN;
  if (ahtOk) {
    sensors_event_t humidity, temp;
    aht.getEvent(&humidity, &temp);
    
    float rawTemp = temp.temperature;
    float rawHum  = humidity.relative_humidity;

    ahtTemp = rawTemp + TEMP_OFFSET;
    // Relatív páratartalom visszaszámolása a korrigált hőmérsékletre (Magnus-közelítés)
    ahtHum = rawHum * exp((17.625 * rawTemp) / (243.04 + rawTemp) - (17.625 * ahtTemp) / (243.04 + ahtTemp));
    ahtHum = constrain(ahtHum, 0.0, 100.0);
  }

  // 2. ENS160 kiolvasása (0x53) + hőmérséklet/páratartalom kompenzáció
  uint8_t aqi = 0;
  uint16_t tvoc = 0, eco2 = 0;
  if (ensOk) {
    if (!isnan(ahtTemp) && !isnan(ahtHum)) {
      ens160.set_envdata(ahtTemp, ahtHum);
    }
    ens160.measure(true);
    aqi  = ens160.getAQI();
    tvoc = ens160.getTVOC();
    eco2 = ens160.geteCO2();
  }

  // Egységes JSON kimenet soros portra
  Serial.print("{");
  Serial.print("\"aht_t\":"); Serial.print(ahtTemp, 1);
  Serial.print(",\"aht_h\":"); Serial.print(ahtHum, 1);
  Serial.print(",\"aqi\":");  Serial.print(aqi);
  Serial.print(",\"tvoc\":"); Serial.print(tvoc);
  Serial.print(",\"eco2\":"); Serial.print(eco2);
  Serial.println("}");
}