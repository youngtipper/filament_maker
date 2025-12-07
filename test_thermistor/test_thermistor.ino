void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);
  
  Serial.println("🔥 СИСТЕМА ГОТОВА К ТЕСТУ");
  Serial.println("========================");
  Serial.println("Команды:");
  Serial.println("TEST1 - тест пинов без подключения");
  Serial.println("TEST2 - тест с подключенным датчиком");
  Serial.println("========================");
}

void loop() {
  if (Serial.available()) {
    String command = Serial.readStringUntil('\n');
    command.trim();
    command.toUpperCase();
    
    if (command == "TEST1") {
      testAllPins();
    }
    else if (command == "TEST2") {
      testWithSensor();
    }
    else {
      Serial.println("❌ Неизвестная команда. Используй TEST1 или TEST2");
    }
  }
  delay(100);
}

void testAllPins() {
  Serial.println("🎯 ТЕСТ 1: ВСЕ ПИНЫ БЕЗ ПОДКЛЮЧЕНИЯ");
  Serial.println("=================================");
  
  int pins[] = {34, 35, 36, 39, 32, 33};
  String status;
  
  for (int i = 0; i < 6; i++) {
    int val = analogRead(pins[i]);
    
    if (val == 0) status = "ОБРЫВ";
    else if (val >= 4095) status = "КЗ";
    else status = "НОРМА";
    
    Serial.print("GPIO");
    Serial.print(pins[i]);
    Serial.print(": ADC=");
    Serial.print(val);
    Serial.print(" - ");
    Serial.println(status);
    
    delay(100);
  }
  Serial.println("=================================");
}

void testWithSensor() {
  Serial.println("🎯 ТЕСТ 2: С ПОДКЛЮЧЕННЫМ ДАТЧИКОМ");
  Serial.println("=================================");
  
  int adc = analogRead(34);
  float voltage = adc * (3.3 / 4095.0);
  
  Serial.print("GPIO34: ADC=");
  Serial.print(adc);
  Serial.print(" V=");
  Serial.print(voltage, 3);
  Serial.print("V - ");
  
  if (adc == 0) {
    Serial.println("❌ ОБРЫВ: TH+ не подключен к GPIO34");
  }
  else if (adc >= 4095) {
    Serial.println("❌ КЗ: TH- не подключен к GND");
  }
  else if (voltage > 3.0) {
    Serial.println("❌ ВЫСОКОЕ НАПРЯЖЕНИЕ: нет термистора в цепи");
  }
  else {
    Serial.println("✅ ЦЕПЬ РАБОТАЕТ");
    
    float resistance = 100000 * (3.3 / voltage - 1.0);
    float temp = 1.0 / (1.0/298.15 + 1.0/3950.0 * log(resistance/100000.0)) - 273.15;
    
    Serial.print("Сопротивление: ");
    Serial.print(resistance / 1000, 1);
    Serial.print("kΩ | Температура: ");
    Serial.print(temp, 1);
    Serial.println("°C");
  }
  Serial.println("=================================");
}
