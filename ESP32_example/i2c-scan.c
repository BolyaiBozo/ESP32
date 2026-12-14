#include <Wire.h>

// ESP32 alapértelmezett I2C lábak
#define SDA_PIN 21
#define SCL_PIN 22

void setup() {
  Serial.begin(115200);
  while (!Serial);

  Wire.begin(SDA_PIN, SCL_PIN);
  Serial.println("\n--- I2C Busz Szken ---");
  Serial.print("SDA: GPIO "); Serial.print(SDA_PIN);
  Serial.print(" | SCL: GPIO "); Serial.println(SCL_PIN);
}

void loop() {
  byte error, address;
  int nDevices = 0;

  Serial.println("\nKereses...");

  for (address = 1; address < 127; address++) {
    Wire.beginTransmission(address);
    error = Wire.endTransmission();

    if (error == 0) {
      Serial.print("Eszkoz talalva -> Cim: 0x");
      if (address < 16) Serial.print("0");
      Serial.print(address, HEX);
      Serial.print("  (");
      printTipusTipp(address);
      Serial.println(")");
      nDevices++;
    } else if (error == 4) {
      Serial.print("Ismeretlen hiba a cimen: 0x");
      if (address < 16) Serial.print("0");
      Serial.println(address, HEX);
    }
  }

  if (nDevices == 0) {
    Serial.println("Nem talalhato I2C eszkoz!");
  } else {
    Serial.print("Osszesen talalt eszkozok szama: ");
    Serial.println(nDevices);
  }

  delay(5000); // 5 masodpercenkent ujraszkennel
}

void printTipusTipp(byte addr) {
  switch (addr) {
    case 0x38: Serial.print("AHT20 / AHT21 homerseklet & paratartalom"); break;
    case 0x52:
    case 0x53: Serial.print("ENS160 levego-minoseg (eCO2, TVOC, AQI)"); break;
    case 0x3C:
    case 0x3D: Serial.print("OLED kijelzo (SSD1306 / SH1106)"); break;
    case 0x76:
    case 0x77: Serial.print("BME280 / BMP280 / BME680 / MS5611 nyomas-homerseklet"); break;
    case 0x23:
    case 0x5C: Serial.print("BH1750 fenyero-erzekelo (lux)"); break;
    case 0x40: Serial.print("SHT21 / HTU21D / INA219 arammero / PCA9685"); break;
    case 0x44:
    case 0x45: Serial.print("SHT30 / SHT31 / SHT40 homerseklet & paratartalom"); break;
    case 0x68: Serial.print("MPU6050 gyorsulasmero / DS3231 RTC ora"); break;
    case 0x20:
    case 0x27: Serial.print("PCF8574 I/O bovito / LCD I2C illeszto"); break;
    case 0x48: Serial.print("ADS1115 ADC / TMP102 / LM75"); break;
    default:   Serial.print("Egyeb I2C eszkoz"); break;
  }
}