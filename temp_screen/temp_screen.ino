#include <TFT_eSPI.h>
#include <EEPROM.h>

// Пины для термометра
const int analogPin = 36;
const int knownResistor = 100000;

// Параметры термистора
const float NOMINAL_RESISTANCE = 100000.0;
const float NOMINAL_TEMP = 25.0;
const float B_COEFFICIENT = 3950.0;

// Калибровка
float calibrationOffset = 0.0;
const float TARGET_CALIBRATION_TEMP = 32.8;

// EEPROM
const int EEPROM_SIZE = 512;
const int CALIBRATION_ADDR = 0;

// ДИСПЛЕЙ
TFT_eSPI tft = TFT_eSPI();

// Переменные для плавного обновления
float lastDisplayedTemp = -100;
unsigned long lastUpdate = 0;
bool displayOn = true;

void setup() {
  Serial.begin(115200);
  
  // Инициализация EEPROM
  EEPROM.begin(EEPROM_SIZE);
  
  // Инициализация АЦП
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);
  
  // Загрузка калибровки
  loadCalibration();
  
  // ИНИЦИАЛИЗАЦИЯ ДИСПЛЕЯ
  tft.init();
  tft.setRotation(0); // Портретная ориентация
  tft.fillScreen(TFT_BLACK);
  
  // Включаем подсветку если нужно
  // pinMode(15, OUTPUT);
  // digitalWrite(15, HIGH);
  
  // Рисуем статичные элементы
  drawStaticElements();
  
  Serial.println("🌡️ ТЕРМОМЕТР С ДИСПЛЕЕМ");
  Serial.print("Загружено смещение: ");
  Serial.print(calibrationOffset, 2);
  Serial.println("°C");
}

void loop() {
  // Читаем и калибруем температуру
  float rawTemp = readRawTemperature();
  float calibratedTemp = rawTemp + calibrationOffset;
  
  // Вывод в Serial для отладки
  Serial.print("Сырая: ");
  Serial.print(rawTemp, 1);
  Serial.print("°C | Калиброванная: ");
  Serial.print(calibratedTemp, 1);
  Serial.print("°C | Смещение: ");
  Serial.print(calibrationOffset, 2);
  Serial.println("°C");
  
  // ОБНОВЛЯЕМ ДИСПЛЕЙ каждые 500мс
  if (millis() - lastUpdate > 500) {
    updateDisplay(calibratedTemp);
    lastUpdate = millis();
  }
  
  // Проверяем команды из Serial
  checkSerialCommands();
  
  delay(100);
}

// ОБНОВЛЕНИЕ ДИСПЛЕЯ - только калиброванная температура!
void updateDisplay(float temperature) {
  // Обновляем только если температура изменилась значительно
  if (abs(temperature - lastDisplayedTemp) < 0.1) {
    return;
  }
  
  // Выбираем цвет в зависимости от температуры
  uint16_t color = getTemperatureColor(temperature);
  
  // Очищаем область температуры
  tft.fillRect(0, 30, 128, 70, TFT_BLACK);
  
  if (temperature < -100) {
    // Режим ошибки
    displayError();
  } else {
    // Режим нормального отображения
    displayTemperature(temperature, color);
  }
  
  lastDisplayedTemp = temperature;
}

// ОТОБРАЖЕНИЕ ТЕМПЕРАТУРЫ
void displayTemperature(float temp, uint16_t color) {
  // Большие цифры температуры
  tft.setTextColor(color, TFT_BLACK);
  tft.setTextSize(4);
  
  // Форматируем строку температуры
  String tempStr = String(temp, 1);
  
  // Центрируем температуру
  int textWidth = tempStr.length() * 20;
  int xPos = (128 - textWidth) / 2;
  
  tft.setCursor(xPos, 35);
  tft.print(tempStr);
  
  // Символ градуса Цельсия
  tft.setTextSize(3);
  tft.print(" C");
  tft.fillCircle(xPos + textWidth + 25, 40, 2, color);
  
  // Статус температуры
  updateStatus(temp, color);
}

// СТАТИЧНЫЕ ЭЛЕМЕНТЫ (рисуются один раз при запуске)
void drawStaticElements() {
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  
  // Заголовок
  tft.setTextSize(2);
  tft.setCursor(15, 5);
  tft.print("ТЕРМОМЕТР");
  
  // Линия под заголовком
  tft.drawFastHLine(0, 25, 128, TFT_WHITE);
  
  // Подпись калибровки внизу
  tft.setTextSize(1);
  tft.setCursor(5, 140);
  tft.print("Калибровка: ");
  tft.print(calibrationOffset, 1);
  tft.print("C");
}

// ОБНОВЛЕНИЕ СТАТУСА
void updateStatus(float temp, uint16_t color) {
  tft.fillRect(0, 105, 128, 15, TFT_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(color, TFT_BLACK);
  
  String status;
  if (temp < 20) {
    status = "ХОЛОДНО";
  } else if (temp < 30) {
    status = "НОРМА";
  } else if (temp < 37) {
    status = "ТЕПЛО";
  } else if (temp < 45) {
    status = "ГОРЯЧО";
  } else {
    status = "ОПАСНО";
  }
  
  // Центрируем статус
  int statusWidth = status.length() * 6;
  int statusX = (128 - statusWidth) / 2;
  
  tft.setCursor(statusX, 105);
  tft.print(status);
}

// ОТОБРАЖЕНИЕ ОШИБКИ
void displayError() {
  tft.setTextColor(TFT_RED, TFT_BLACK);
  tft.setTextSize(2);
  tft.setCursor(25, 50);
  tft.print("ОШИБКА");
  tft.setCursor(15, 75);
  tft.print("ДАТЧИКА");
}

// ЦВЕТ В ЗАВИСИМОСТИ ОТ ТЕМПЕРАТУРЫ
uint16_t getTemperatureColor(float temp) {
  if (temp < 20) return TFT_CYAN;
  else if (temp < 30) return TFT_GREEN;
  else if (temp < 37) return TFT_YELLOW;
  else if (temp < 45) return TFT_ORANGE;
  else return TFT_RED;
}

// ============================================================================
// ФУНКЦИИ КАЛИБРОВКИ (остаются такими же)
// ============================================================================

void loadCalibration() {
  EEPROM.get(CALIBRATION_ADDR, calibrationOffset);
  if (isnan(calibrationOffset) || calibrationOffset < -50 || calibrationOffset > 50) {
    calibrationOffset = 0.0;
  }
}

void saveCalibration() {
  EEPROM.put(CALIBRATION_ADDR, calibrationOffset);
  EEPROM.commit();
}

float readRawTemperature() {
  int adcValue = analogRead(analogPin);
  float voltage = (adcValue * 3.3) / 4095.0;
  if (voltage > 3.2 || voltage < 0.1) return -999;
  float resistance = knownResistor * (voltage / (3.3 - voltage));
  return resistanceToTemperature(resistance);
}

void autoCalibrate() {
  Serial.println("🎯 КАЛИБРОВКА... Зажмите датчик");
  delay(5000);
  
  float sumTemperatures = 0;
  int measurementsCount = 0;
  
  for (int i = 0; i < 10; i++) {
    float currentTemp = readRawTemperature();
    if (currentTemp > 0) {
      sumTemperatures += currentTemp;
      measurementsCount++;
      Serial.print("📈 ");
      Serial.print(i + 1);
      Serial.print("/10: ");
      Serial.print(currentTemp, 1);
      Serial.println("°C");
    }
    delay(3000);
  }
  
  if (measurementsCount > 0) {
    float averageRawTemp = sumTemperatures / measurementsCount;
    calibrationOffset = TARGET_CALIBRATION_TEMP - averageRawTemp;
    
    Serial.println("✅ КАЛИБРОВКА ЗАВЕРШЕНА!");
    Serial.print("Смещение: ");
    Serial.print(calibrationOffset, 2);
    Serial.println("°C");
    
    saveCalibration();
    
    // Перерисовываем подпись калибровки на экране
    tft.fillRect(5, 140, 120, 10, TFT_BLACK);
    tft.setTextSize(1);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setCursor(5, 140);
    tft.print("Калибровка: ");
    tft.print(calibrationOffset, 1);
    tft.print("C");
  }
}

void checkSerialCommands() {
  if (Serial.available()) {
    String command = Serial.readStringUntil('\n');
    command.trim();
    command.toLowerCase();
    
    if (command == "auto_cal") {
      autoCalibrate();
    }
    else if (command == "reset") {
      calibrationOffset = 0.0;
      saveCalibration();
      Serial.println("🔄 Калибровка сброшена");
    }
  }
}

float resistanceToTemperature(float resistance) {
  if (resistance <= 0 || resistance > 10000000) return -999;
  float logResistance = log(resistance / NOMINAL_RESISTANCE);
  float inverseTemp = (1.0 / (NOMINAL_TEMP + 273.15)) + (logResistance / B_COEFFICIENT);
  return (1.0 / inverseTemp) - 273.15;
}
