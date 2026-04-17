// ESP8266 Relay Control (Pump)

#define RELAY_PIN 13   // D7 → GPIO13

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);

  // Start OFF
  digitalWrite(RELAY_PIN, HIGH);  
}

void loop() {
  Serial.println("Pump ON");
  digitalWrite(RELAY_PIN, LOW);   // ON (LOW trigger)

  delay(5000);

  Serial.println("Pump OFF");
  digitalWrite(RELAY_PIN, HIGH);  // OFF

  delay(5000);
}
