#define LD2410_OUT_PIN 4   // Az LD2410C OUT lába ide csatlakozik
#define LED_PIN        2   // A legtöbb ESP32 dev board alaplapi LED-je (GPIO 2)

bool lastState = false;

void setup() {
  Serial.begin(115200);
  pinMode(LD2410_OUT_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  Serial.println("LD2410C jelenleterzekelo inditva...");
}

void loop() {
  // HIGH = jelenlet erzekelve, LOW = nincs jelenlet
  bool presence = (digitalRead(LD2410_OUT_PIN) == HIGH);

  digitalWrite(LED_PIN, presence ? HIGH : LOW);

  // Csak allapotvaltozaskor kuldunk uzenetet a soros portra
  if (presence != lastState) {
    lastState = presence;
    if (presence) {
      Serial.println("{\"presence\":true,\"state\":\"Ember erzekelve\"}");
    } else {
      Serial.println("{\"presence\":false,\"state\":\"Nincs jelenlet\"}");
    }
  }

  delay(50);
}