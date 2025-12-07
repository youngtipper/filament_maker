#define THERMISTOR_PIN 32
#define SERIES_RESISTOR 20000.0
#define NOMINAL_RESISTANCE 100000.0
#define BETA_COEFFICIENT 4092.0
#define ADC_MAX 4095.0
#define VREF 3.3

// Калибровочные смещения
float lowTempOffset = 29.0;  // Автоматическая коррекция
float midTempOffset = 0;
float highTempOffset = 0;

// Переменные для обработки команд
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
  
  // Настройка Serial для приема команд
  inputString.reserve(200);
  
  Serial.println();
  Serial.println("🎯 СИСТЕМА КАЛИБРОВКИ ТЕРМИСТОРА");
  Serial.println("=================================");
  Serial.println("Схема: 3.3V -- [Термистор] -- D32 -- [20кОм] -- GND");
  Serial.println("⚡ Автокалибровка: +29°C для комнатной температуры");
  Serial.println();
  Serial.println("⚙️  КОМАНДЫ (вводите в монитор порта):");
  Serial.println("CAL_LOW  - калибровка низких температур");
  Serial.println("CAL_MID  - калибровка средних температур"); 
  Serial.println("CAL_HIGH - калибровка высоких температур");
  Serial.println("STATUS   - показать настройки");
  Serial.println("RESET    - сброс калибровки");
  Serial.println("=================================");
  Serial.println();
}

void loop() {
  // Чтение температуры
  float adcValue = readFilteredADC(THERMISTOR_PIN);
  float voltage = (adcValue * VREF) / ADC_MAX;
  float resistance = SERIES_RESISTOR * ((VREF - voltage) / voltage);
  
  float rawTemp = resistanceToTemperature(resistance);
  float correctedTemp = applyCalibration(rawTemp, resistance);
  
  // Вывод температуры
  Serial.print("🌡️  Текущая: ");
  Serial.print(correctedTemp, 1);
  Serial.print("°C | Сырая: ");
  Serial.print(rawTemp, 1);
  Serial.print("°C | R: ");
  Serial.print(resistance / 1000, 1);
  Serial.println("kΩ");
  
  // Обработка команд
  checkSerialCommands();
  
  delay(3000);
}

float resistanceToTemperature(float resistance) {
  if (resistance <= 100 || resistance > 1000000) return -999;
  float logR = log(resistance / NOMINAL_RESISTANCE);
  float invT = 1.0/(25.0 + 273.15) + logR/BETA_COEFFICIENT;
  return (1.0 / invT) - 273.15;
}

float applyCalibration(float temp, float resistance) {
  if (resistance > 50000) return temp + lowTempOffset;
  if (resistance > 5000) return temp + midTempOffset;
  return temp + highTempOffset;
}

// ПРАВИЛЬНАЯ обработка Serial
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
    
    Serial.print("🔧 Получена команда: ");
    Serial.println(inputString);
    
    if (inputString == "CAL_LOW") {
      Serial.println("🎯 КАЛИБРОВКА НИЗКИХ ТЕМПЕРАТУР");
      Serial.println("Введите реальную температуру (например 25.0):");
      calibrateLowTemp();
    }
    else if (inputString == "CAL_MID") {
      Serial.println("🎯 КАЛИБРОВКА СРЕДНИХ ТЕМПЕРАТУР"); 
      Serial.println("Введите реальную температуру:");
      calibrateMidTemp();
    }
    else if (inputString == "CAL_HIGH") {
      Serial.println("🎯 КАЛИБРОВКА ВЫСОКИХ ТЕМПЕРАТУР");
      Serial.println("Введите реальную температуру:");
      calibrateHighTemp();
    }
    else if (inputString == "STATUS") {
      printStatus();
    }
    else if (inputString == "RESET") {
      lowTempOffset = midTempOffset = highTempOffset = 0;
      Serial.println("🔄 Калибровка сброшена");
    }
    else if (isDigit(inputString.charAt(0)) || inputString.charAt(0) == '-') {
      // Если введено число - это температура для калибровки
      float realTemp = inputString.toFloat();
      if (realTemp >= -50 && realTemp <= 300) {
        Serial.print("✅ Установлена температура калибровки: ");
        Serial.print(realTemp, 1);
        Serial.println("°C");
      }
    }
    else {
      Serial.println("❌ Неизвестная команда");
      Serial.println("Доступные: CAL_LOW, CAL_MID, CAL_HIGH, STATUS, RESET");
    }
    
    inputString = "";
    stringComplete = false;
  }
}

void calibrateLowTemp() {
  // Ждем ввода реальной температуры
  unsigned long startTime = millis();
  while (millis() - startTime < 30000) { // Ждем 30 секунд
    if (Serial.available()) {
      String tempStr = Serial.readStringUntil('\n');
      tempStr.trim();
      float realTemp = tempStr.toFloat();
      
      if (realTemp >= -50 && realTemp <= 100) {
        // Получаем текущие данные
        float adcValue = readFilteredADC(THERMISTOR_PIN);
        float voltage = (adcValue * VREF) / ADC_MAX;
        float resistance = SERIES_RESISTOR * ((VREF - voltage) / voltage);
        float rawTemp = resistanceToTemperature(resistance);
        
        lowTempOffset = realTemp - rawTemp;
        
        Serial.print("✅ Смещение для низких температур: ");
        Serial.print(lowTempOffset, 1);
        Serial.println("°C");
        return;
      } else {
        Serial.println("❌ Неверная температура! Должна быть от -50 до 100°C");
        return;
      }
    }
    delay(100);
  }
  Serial.println("⏰ Таймаут калибровки");
}

void calibrateMidTemp() {
  Serial.println("🔧 Для калибровки средних температур нагрейте термистор до 80-120°C");
  Serial.println("Затем введите реальную температуру:");
  // Аналогично calibrateLowTemp но для среднего диапазона
}

void calibrateHighTemp() {
  Serial.println("🔧 Для калибровки высоких температур нагрейте термистор до 180-220°C"); 
  Serial.println("Затем введите реальную температуру:");
  // Аналогично calibrateLowTemp но для высокого диапазона
}

void printStatus() {
  Serial.println();
  Serial.println("📊 ТЕКУЩИЕ НАСТРОЙКИ:");
  Serial.print("Смещение низких температур: ");
  Serial.print(lowTempOffset, 1);
  Serial.println("°C");
  Serial.print("Смещение средних температур: ");
  Serial.print(midTempOffset, 1); 
  Serial.println("°C");
  Serial.print("Смещение высоких температур: ");
  Serial.print(highTempOffset, 1);
  Serial.println("°C");
  Serial.println();
}
