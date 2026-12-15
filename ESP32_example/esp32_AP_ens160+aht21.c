#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Adafruit_AHTX0.h>
#include <ScioSense_ENS160.h>

#define SDA_PIN 21
#define SCL_PIN 22

// --- ACCESS POINT BEÁLLÍTÁSOK ---
const char* AP_SSID = "Levego_Szenzor";
const char* AP_PASS = "12345678"; // Minimum 8 karakter!

// Kalibrációs eltolás az ENS160 önmelegedése miatt
const float TEMP_OFFSET = -4.5;

Adafruit_AHTX0 aht;
ScioSense_ENS160 ens160(ENS160_I2CADDR_1); // 0x53
WebServer server(80);

bool ahtOk = false, ensOk = false;
uint32_t lastRead = 0;

// Mért értékek tárolása
float ahtTemp = 0.0, ahtHum = 0.0;
uint8_t aqi = 0;
uint16_t tvoc = 0, eco2 = 0;

// JSON végpont a dinamikus frissítéshez (/data)
void handleData() {
  String json = "{";
  json += "\"t\":" + String(ahtTemp, 1) + ",";
  json += "\"h\":" + String(ahtHum, 1) + ",";
  json += "\"aqi\":" + String(aqi) + ",";
  json += "\"tvoc\":" + String(tvoc) + ",";
  json += "\"eco2\":" + String(eco2);
  json += "}";
  server.send(200, "application/json", json);
}

// Mobilbarát weboldal (/)
void handleRoot() {
  String html = R"rawliteral(
<!DOCTYPE html>
<html lang="hu">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Levegőminőség</title>
  <style>
    body { font-family: sans-serif; background: #121212; color: #eee; text-align: center; padding: 15px; }
    .card { background: #1e1e1e; border-radius: 12px; padding: 16px; margin: 10px auto; max-width: 360px; box-shadow: 0 4px 10px rgba(0,0,0,0.4); }
    .val { font-size: 2.2em; font-weight: bold; margin-top: 5px; }
    .lbl { font-size: 0.9em; color: #aaa; text-transform: uppercase; letter-spacing: 1px; }
  </style>
</head>
<body>
  <h2>Levegőminőség-mérő</h2>
  <div class="card"><div class="lbl">Hőmérséklet</div><div class="val" id="t">-- °C</div></div>
  <div class="card"><div class="lbl">Páratartalom</div><div class="val" id="h">-- %</div></div>
  <div class="card"><div class="lbl">AQI (1–5)</div><div class="val" id="aqi">--</div></div>
  <div class="card"><div class="lbl">eCO2</div><div class="val" id="eco2">-- ppm</div></div>
  <div class="card"><div class="lbl">TVOC</div><div class="val" id="tvoc">-- ppb</div></div>

  <script>
    const aqiText = ["Bemelegedés", "1 - Kiváló", "2 - Jó", "3 - Közepes", "4 - Rossz", "5 - Egészségtelen"];
    const aqiColor = ["#888", "#32CD32", "#90EE90", "#FFD700", "#FFA500", "#FF4444"];

    async function frissit() {
      try {
        const res = await fetch('/data');
        const d = await res.json();
        document.getElementById('t').innerText = d.t.toFixed(1) + ' °C';
        document.getElementById('h').innerText = d.h.toFixed(1) + ' %';
        document.getElementById('eco2').innerText = d.eco2 + ' ppm';
        document.getElementById('tvoc').innerText = d.tvoc + ' ppb';
        const aqiEl = document.getElementById('aqi');
        aqiEl.innerText = aqiText[d.aqi] || d.aqi;
        aqiEl.style.color = aqiColor[d.aqi] || '#eee';
      } catch (e) {}
    }
    setInterval(frissit, 2000);
    frissit();
  </script>
</body>
</html>
)rawliteral";
  server.send(200, "text/html", html);
}

void setup() {
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN);
  delay(500);

  ahtOk = aht.begin();
  if (ens160.begin()) {
    ensOk = ens160.setMode(ENS160_OPMODE_STD);
  }

  // Wi-Fi Access Point indítása
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.print("AP elindult. IP cim: ");
  Serial.println(WiFi.softAPIP()); // Alapértelmezetten: 192.168.4.1

  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.begin();
}

void loop() {
  server.handleClient();

  if (millis() - lastRead < 2000) return;
  lastRead = millis();

  if (ahtOk) {
    sensors_event_t humidity, temp;
    aht.getEvent(&humidity, &temp);
    float rawTemp = temp.temperature;
    float rawHum  = humidity.relative_humidity;

    ahtTemp = rawTemp + TEMP_OFFSET;
    ahtHum  = rawHum * exp((17.625 * rawTemp) / (243.04 + rawTemp) - (17.625 * ahtTemp) / (243.04 + ahtTemp));
    ahtHum  = constrain(ahtHum, 0.0, 100.0);
  }

  if (ensOk) {
    ens160.set_envdata(ahtTemp, ahtHum);
    ens160.measure(true);
    aqi  = ens160.getAQI();
    tvoc = ens160.getTVOC();
    eco2 = ens160.geteCO2();
  }
}