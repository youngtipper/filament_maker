const int RELAY_PIN = 25;
bool heaterState = false;

void setup() {
  Serial.begin(115200);
  
  // Инициализация реле
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW); // Нагреватель ВЫКЛЮЧЕН
  
  Serial.println("🔥 СИСТЕМА УПРАВЛЕНИЯ НАГРЕВАТЕЛЕМ");
  Serial.println("=================================");
  Serial.println("Питание ESP32 и реле: USB ноутбука");
  Serial.println("Питание нагревателя: Блок 12V");
  Serial.println("Реле питается от VIN (5V) ESP32");
  Serial.println("=================================");
  Serial.println("Команды: ON, OFF, PULSE, STATUS");
  Serial.println("=================================");
}

void loop() {
  if (Serial.available()) {
    String command = Serial.readStringUntil('\n');
    command.trim();
    command.toUpperCase();
    
    if (command == "ON") {
      heaterState = true;
      digitalWrite(RELAY_PIN, HIGH);
      Serial.println("🎯 НАГРЕВАТЕЛЬ ВКЛЮЧЕН");
      Serial.println("⚠️  Должен быть слышен щелчок реле!");
    }
    else if (command == "OFF") {
      heaterState = false;
      digitalWrite(RELAY_PIN, LOW);
      Serial.println("⭕ НАГРЕВАТЕЛЬ ВЫКЛЮЧЕН");
    }
    else if (command == "PULSE") {
      Serial.println("⚡ ИМПУЛЬС 5 СЕКУНД...");
      digitalWrite(RELAY_PIN, HIGH);
      delay(5000);
      digitalWrite(RELAY_PIN, LOW);
      heaterState = false;
      Serial.println("⭕ ИМПУЛЬС ЗАВЕРШЕН");
    }
    else if (command == "STATUS") {
      Serial.print("Состояние нагревателя: ");
      Serial.println(heaterState ? "ВКЛЮЧЕН" : "ВЫКЛЮЧЕН");
    }
  }
  
  delay(100);
}
