#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>
#include <EEPROM.h>

// Пины дисплея
#define TFT_CS   5
#define TFT_RST  4  
#define TFT_DC   2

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
Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);

// Переменные для плавного обновления
float lastDisplayedTemp = -100;
unsigned long lastUpdate = 0;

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
  delay(500);
  pinMode(TFT_RST, OUTPUT);
  digitalWrite(TFT_RST, HIGH);
  delay(100);
  digitalWrite(TFT_RST, LOW);
  delay(150);
  digitalWrite(TFT_RST, HIGH);
  delay(250);
  
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(0); // Портретная ориентация
  tft.fillScreen(ST77XX_BLACK);
  
  // Рисуем статичные элементы
  drawStaticElements();
  
  Serial.println("THERMOMETER WITH DISPLAY");
  Serial.print("Loaded offset: ");
  Serial.print(calibrationOffset, 2);
  Serial.println("C");
}

void loop() {
  // Читаем и калибруем температуру
  float rawTemp = readRawTemperature();
  float calibratedTemp = rawTemp + calibrationOffset;
  
  // Вывод в Serial для отладки
  Serial.print("Raw: ");
  Serial.print(rawTemp, 1);
  Serial.print("C | Calibrated: ");
  Serial.print(calibratedTemp, 1);
  Serial.print("C | Offset: ");
  Serial.print(calibrationOffset, 2);
  Serial.println("C");
  
  // ОБНОВЛЯЕМ ДИСПЛЕЙ каждые 500мс
  if (millis() - lastUpdate > 500) {
    updateDisplay(calibratedTemp);
    lastUpdate = millis();
  }
  
  // Проверяем команды из Serial
  checkSerialCommands();
  
  delay(100);
}

// ОБНОВЛЕНИЕ ДИСПЛЕЯ
void updateDisplay(float temperature) {
  // Обновляем только если температура изменилась значительно
  if (abs(temperature - lastDisplayedTemp) < 0.1) {
    return;
  }
  
  // Выбираем цвет в зависимости от температуры
  uint16_t color = getTemperatureColor(temperature);
  
  // Очищаем область температуры
  tft.fillRect(0, 30, 128, 70, ST77XX_BLACK);
  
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
  tft.setTextColor(color);
  tft.setTextSize(3);
  
  // Форматируем строку температуры
  String tempStr = String(temp, 1);
  
  // Центрируем температуру
  int textWidth = tempStr.length() * 18;
  int xPos = (128 - textWidth) / 2;
  
  tft.setCursor(xPos, 40);
  tft.print(tempStr);
  
  // Символ градуса Цельсия
  tft.setTextSize(2);
  tft.print(" C");
  
  // Точка для градуса
  tft.fillCircle(xPos + textWidth + 25, 42, 2, color);
  
  // Статус температуры (АНГЛИЙСКИЙ)
  updateStatus(temp, color);
}

// СТАТИЧНЫЕ ЭЛЕМЕНТЫ (АНГЛИЙСКИЙ)
void drawStaticElements() {
  tft.setTextColor(ST77XX_WHITE);
  
  // Заголовок
  tft.setTextSize(2);
  tft.setCursor(25, 5);
  tft.print("THERM");
  
  // Линия под заголовком
  tft.drawFastHLine(0, 25, 128, ST77XX_WHITE);
  
  // Подпись калибровки внизу
  tft.setTextSize(1);
  tft.setCursor(5, 140);
  tft.print("Calibr: ");
  tft.print(calibrationOffset, 1);
  tft.print("C");
}

// ОБНОВЛЕНИЕ СТАТУСА (АНГЛИЙСКИЙ)
void updateStatus(float temp, uint16_t color) {
  tft.fillRect(0, 105, 128, 15, ST77XX_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(color);
  
  String status;
  if (temp < 20) {
    status = "COLD";
  } else if (temp < 30) {
    status = "NORMAL";
  } else if (temp < 37) {
    status = "WARM";
  } else if (temp < 45) {
    status = "HOT";
  } else {
    status = "DANGER";
  }
  
  // Центрируем статус
  int statusWidth = status.length() * 6;
  int statusX = (128 - statusWidth) / 2;
  
  tft.setCursor(statusX, 105);
  tft.print(status);
}

// ОТОБРАЖЕНИЕ ОШИБКИ (АНГЛИЙСКИЙ)
void displayError() {
  tft.setTextColor(ST77XX_RED);
  tft.setTextSize(2);
  tft.setCursor(30, 50);
  tft.print("ERROR");
  tft.setCursor(20, 75);
  tft.print("SENSOR");
}

// ЦВЕТ В ЗАВИСИМОСТИ ОТ ТЕМПЕРАТУРЫ
uint16_t getTemperatureColor(float temp) {
  if (temp < 20) return ST77XX_CYAN;
  else if (temp < 30) return ST77XX_GREEN;
  else if (temp < 37) return ST77XX_YELLOW;
  else if (temp < 45) return ST77XX_ORANGE;
  else return ST77XX_RED;
}

// ============================================================================
// ФУНКЦИИ КАЛИБРОВКИ И ТЕРМОМЕТРА (без изменений)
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
  Serial.println("CALIBRATION... Hold sensor");
  delay(5000);
  
  float sumTemperatures = 0;
  int measurementsCount = 0;
  
  for (int i = 0; i < 10; i++) {
    float currentTemp = readRawTemperature();
    if (currentTemp > 0) {
      sumTemperatures += currentTemp;
      measurementsCount++;
      Serial.print("Measurement ");
      Serial.print(i + 1);
      Serial.print("/10: ");
      Serial.print(currentTemp, 1);
      Serial.println("C");
    }
    delay(3000);
  }
  
  if (measurementsCount > 0) {
    float averageRawTemp = sumTemperatures / measurementsCount;
    calibrationOffset = TARGET_CALIBRATION_TEMP - averageRawTemp;
    
    Serial.println("CALIBRATION COMPLETE!");
    Serial.print("Offset: ");
    Serial.print(calibrationOffset, 2);
    Serial.println("C");
    
    saveCalibration();
    
    // Перерисовываем подпись калибровки на экране
    tft.fillRect(5, 140, 120, 10, ST77XX_BLACK);
    tft.setTextSize(1);
    tft.setTextColor(ST77XX_WHITE);
    tft.setCursor(5, 140);
    tft.print("Calibr: ");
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
      Serial.println("Calibration reset");
    }
  }
}

float resistanceToTemperature(float resistance) {
  if (resistance <= 0 || resistance > 10000000) return -999;
  float logResistance = log(resistance / NOMINAL_RESISTANCE);
  float inverseTemp = (1.0 / (NOMINAL_TEMP + 273.15)) + (logResistance / B_COEFFICIENT);
  return (1.0 / inverseTemp) - 273.15;
}
