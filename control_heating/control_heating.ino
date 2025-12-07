#define THERMISTOR_PIN 32
#define RELAY_PIN 25
#define SERIES_RESISTOR 20000.0
#define NOMINAL_RESISTANCE 100000.0
#define BETA_COEFFICIENT 4092.0
#define ADC_MAX 4095.0
#define VREF 3.3

// Система управления
struct SystemState {
  float currentTemp;
  float targetTemp;
  bool heaterState;
  bool autoMode;
  bool safetyLock;
};

SystemState sys = {0, 200.0, false, false, false};

// Настройки
const float TEMP_HYSTERESIS = 2.0;
const float MAX_SAFE_TEMP = 280.0;
unsigned long lastControlTime = 0;
const unsigned long CONTROL_INTERVAL = 1000;

// Калибровка
float tempOffset = 0.0;

String inputString = "";
bool stringComplete = false;

float readFilteredADC(int pin, int samples = 5) {
  long sum = 0;
  for (int i = 0; i < samples; i++) {
    sum += analogRead(pin);
    delay(1);
  }
  return sum / (float)samples;
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);
  
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW); // Нагрев ВКЛЮЧЕН
  
  Serial.println();
  Serial.println("🔥 УМНАЯ СИСТЕМА КОНТРОЛЯ ТЕМПЕРАТУРЫ");
  Serial.println("====================================");
  Serial.println("Схема: Реле 3.3V | Нагреватель к NC");
  Serial.println("====================================");
  Serial.println("⚙️  КОМАНДЫ УПРАВЛЕНИЯ:");
  Serial.println("ON / OFF        - ручное управление");
  Serial.println("AUTO_ON         - авторежим (200°C)");
  Serial.println("AUTO_OFF        - выключить авторежим");
  Serial.println("TEMP 190        - установить температуру");
  Serial.println();
  Serial.println("⚙️  КОМАНДЫ КАЛИБРОВКИ:");
  Serial.println("CAL             - калибровка датчика");
  Serial.println("STATUS          - полный статус");
  Serial.println("====================================");
}

void loop() {
  // Чтение температуры
  readTemperature();
  
  // Управление нагревом
  if (millis() - lastControlTime >= CONTROL_INTERVAL) {
    controlHeater();
    lastControlTime = millis();
  }
  
  // Вывод статуса
  printStatus();
  
  // Обработка команд
  checkSerialCommands();
  
  delay(1000);
}

void readTemperature() {
  float adcValue = readFilteredADC(THERMISTOR_PIN);
  float voltage = (adcValue * VREF) / ADC_MAX;
  
  if (voltage < 0.1 || voltage > 3.2) {
    sys.currentTemp = -999;
    return;
  }
  
  float resistance = SERIES_RESISTOR * ((VREF - voltage) / voltage);
  float rawTemp = resistanceToTemperature(resistance);
  sys.currentTemp = rawTemp + tempOffset;
}

float resistanceToTemperature(float resistance) {
  if (resistance <= 100 || resistance > 1000000) return -999;
  float logR = log(resistance / NOMINAL_RESISTANCE);
  float invT = 1.0/(25.0 + 273.15) + logR/BETA_COEFFICIENT;
  return (1.0 / invT) - 273.15;
}

void controlHeater() {
  if (!sys.autoMode || sys.safetyLock) return;
  
  // Проверка безопасности
  if (sys.currentTemp > MAX_SAFE_TEMP) {
    setHeater(false);
    sys.safetyLock = true;
    Serial.println("🚨 АВАРИЯ! Превышена максимальная температура!");
    return;
  }
  
  // ПИД-подобное управление
  if (sys.currentTemp < (sys.targetTemp - TEMP_HYSTERESIS)) {
    setHeater(true); // ВКЛЮЧИТЬ нагрев
  } 
  else if (sys.currentTemp >= sys.targetTemp) {
    setHeater(false); // ВЫКЛЮЧИТЬ нагрев
  }
}

void setHeater(bool state) {
  // Инвертированная логика: LOW = нагрев ВКЛ, HIGH = нагрев ВЫКЛ
  if (state) {
    digitalWrite(RELAY_PIN, LOW); // ВКЛЮЧИТЬ нагрев
  } else {
    digitalWrite(RELAY_PIN, HIGH); // ВЫКЛЮЧИТЬ нагрев
  }
  
  if (sys.heaterState != state) {
    sys.heaterState = state;
    Serial.print("🎯 Нагрев: ");
    Serial.println(state ? "ВКЛ" : "ВЫКЛ");
  }
}

void checkSerialCommands() {
  while (Serial.available()) {
    char inChar = (char)Serial.read();
    if (inChar == '\n') {
      stringComplete = true;
      break;
    }
    if (inChar != '\r') {
      inputString += inChar;
    }
  }
  
  if (stringComplete) {
    inputString.trim();
    inputString.toUpperCase();
    
    Serial.print("🔧 Команда: ");
    Serial.println(inputString);
    
    if (inputString == "ON") {
      sys.autoMode = false;
      setHeater(true);
    }
    else if (inputString == "OFF") {
      sys.autoMode = false;
      setHeater(false);
    }
    else if (inputString == "AUTO_ON") {
      sys.autoMode = true;
      sys.safetyLock = false;
      Serial.print("🤖 АВТОРЕЖИМ: ");
      Serial.print(sys.targetTemp, 1);
      Serial.println("°C");
    }
    else if (inputString == "AUTO_OFF") {
      sys.autoMode = false;
      setHeater(false);
      Serial.println("🤖 АВТОРЕЖИМ ВЫКЛЮЧЕН");
    }
    else if (inputString.startsWith("TEMP ")) {
      float newTemp = inputString.substring(5).toFloat();
      if (newTemp >= 50 && newTemp <= 250) {
        sys.targetTemp = newTemp;
        Serial.print("🎯 Целевая температура: ");
        Serial.print(sys.targetTemp, 1);
        Serial.println("°C");
      }
    }
    else if (inputString == "CAL") {
      calibrateTemperature();
    }
    else if (inputString == "STATUS") {
      printDetailedStatus();
    }
    else if (inputString == "RESET") {
      sys.safetyLock = false;
      Serial.println("🔄 Сброс блокировки");
    }
    
    inputString = "";
    stringComplete = false;
  }
}

void calibrateTemperature() {
  Serial.println("🎯 КАЛИБРОВКА ДАТЧИКА");
  Serial.println("Измерьте реальную температуру и введите её:");
  
  unsigned long startTime = millis();
  while (millis() - startTime < 30000) {
    if (Serial.available()) {
      String tempStr = Serial.readStringUntil('\n');
      tempStr.trim();
      float realTemp = tempStr.toFloat();
      
      if (realTemp >= 0 && realTemp <= 100) {
        tempOffset = realTemp - sys.currentTemp;
        Serial.print("✅ Смещение: ");
        Serial.print(tempOffset, 1);
        Serial.println("°C");
        return;
      }
    }
    delay(100);
  }
  Serial.println("⏰ Таймаут калибровки");
}

void printStatus() {
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint < 5000) return;
  
  Serial.print("🌡️ ");
  Serial.print(sys.currentTemp, 1);
  Serial.print("°C | Цель: ");
  Serial.print(sys.targetTemp, 1);
  Serial.print("°C | Нагрев: ");
  Serial.print(sys.heaterState ? "ВКЛ" : "ВЫКЛ");
  Serial.print(" | Режим: ");
  Serial.println(sys.autoMode ? "АВТО" : "РУЧНОЙ");
  
  lastPrint = millis();
}

void printDetailedStatus() {
  Serial.println();
  Serial.println("📊 ДЕТАЛЬНЫЙ СТАТУС:");
  Serial.print("Температура: ");
  Serial.print(sys.currentTemp, 1);
  Serial.println("°C");
  Serial.print("Целевая: ");
  Serial.print(sys.targetTemp, 1);
  Serial.println("°C");
  Serial.print("Нагреватель: ");
  Serial.println(sys.heaterState ? "ВКЛЮЧЕН" : "ВЫКЛЮЧЕН");
  Serial.print("Режим: ");
  Serial.println(sys.autoMode ? "АВТОМАТИЧЕСКИЙ" : "РУЧНОЙ");
  Serial.print("Безопасность: ");
  Serial.println(sys.safetyLock ? "БЛОКИРОВКА 🔒" : "НОРМА 🔓");
  Serial.print("Смещение: ");
  Serial.print(tempOffset, 1);
  Serial.println("°C");
  Serial.println();
}
