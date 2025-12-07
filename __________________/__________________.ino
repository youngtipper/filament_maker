void setup() {
  Serial.begin(115200);
  pinMode(2, OUTPUT); // Встроенный светодиод
}

void loop() {
  digitalWrite(2, HIGH);
  Serial.println("ESP32 работает! GPIO36 готов к измерениям.");
  delay(1000);
  digitalWrite(2, LOW);
  delay(1000);
}
