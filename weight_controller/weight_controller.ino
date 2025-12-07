// Пины для 6 фоторезисторов
const int PHOTO_PINS[6] = {35, 34, 25, 33, 26, 27};

// Пины для 3 светодиодов
const int LED_PINS[3] = {4, 5, 17};

// Калибровочные значения для 3 пар
int zeroValues[3][2] = {0}; // [пара][фоторезистор]
bool isCalibrated = false;
bool isMeasuring = false;

void setup() {
  Serial.begin(115200);
  
  // ВКЛЮЧАЕМ СВЕТОДИОДЫ НА ПОСТОЯННОЕ ГОРЕНИЕ
  for (int i = 0; i < 3; i++) {
    pinMode(LED_PINS[i], OUTPUT);
    digitalWrite(LED_PINS[i], HIGH); // Постоянно горят
  }
  
  Serial.println("=== СИСТЕМА КОНТРОЛЯ ДИАМЕТРА ФИЛАМЕНТА ===");
  Serial.println("💡 Светодиоды включены на постоянное горение");
  Serial.println("Команды:");
  Serial.println("c - калибровка (установить идеальный диаметр)");
  Serial.println("m - начать измерения");
  Serial.println("s - остановить измерения");
  Serial.println("r - сброс калибровки");
  Serial.println("------------------------------------------");
}

void loop() {
  // Обработка команд
  if (Serial.available()) {
    char command = Serial.read();
    
    switch(command) {
      case 'c': 
        calibrateSystem();
        break;
      case 'm':
        startMeasurement();
        break;
      case 's':
        stopMeasurement();
        break;
      case 'r':
        resetCalibration();
        break;
    }
  }
  
  // Если идет измерение - продолжаем измерять
  if (isMeasuring) {
    measureAndDisplay();
    delay(500); // Измерения каждые 500ms
  }
}

void calibrateSystem() {
  if (isMeasuring) {
    Serial.println("❌ Сначала остановите измерения (команда 's')");
    return;
  }
  
  Serial.println("\n🎯 КАЛИБРОВКА: Установите идеальный филамент");
  Serial.println("Протяните эталонный филамент и нажмите любую клавишу...");
  
  // Очищаем буфер перед ожиданием
  while(Serial.available()) Serial.read();
  
  // Ждем нажатия клавиши
  while(!Serial.available()) {
    delay(100);
  }
  Serial.read(); // Очищаем буфер
  
  // Читаем значения со всех фоторезисторов
  Serial.println("📊 Считываю эталонные значения...");
  delay(2000); // Даем время на стабилизацию
  
  for (int pair = 0; pair < 3; pair++) {
    for (int sensor = 0; sensor < 2; sensor++) {
      int pinIndex = pair * 2 + sensor;
      
      // Усредняем несколько измерений
      long sum = 0;
      for (int i = 0; i < 10; i++) {
        sum += analogRead(PHOTO_PINS[pinIndex]);
        delay(50);
      }
      zeroValues[pair][sensor] = sum / 10;
      
      Serial.printf("Пара %d, датчик %d: %d\n", 
                   pair + 1, sensor + 1, zeroValues[pair][sensor]);
    }
  }
  
  isCalibrated = true;
  Serial.println("✅ Калибровка завершена!");
  printCalibrationInfo();
}

void startMeasurement() {
  if (!isCalibrated) {
    Serial.println("❌ Сначала выполните калибровку (команда 'c')");
    return;
  }
  
  if (isMeasuring) {
    Serial.println("📊 Измерения уже запущены");
    return;
  }
  
  Serial.println("\n📏 ЗАПУСК ИЗМЕРЕНИЙ");
  Serial.println("Протягивайте филамент для контроля диаметра");
  Serial.println("Для остановки введите 's'");
  Serial.println("Пауза 3 секунды перед началом...");
  
  delay(3000);
  
  Serial.println("Пара | Д1 отклон | Д2 отклон | Диаметр | Статус");
  Serial.println("-----|-----------|-----------|---------|-------");
  
  isMeasuring = true;
}

void stopMeasurement() {
  if (!isMeasuring) {
    Serial.println("❌ Измерения не запущены");
    return;
  }
  
  isMeasuring = false;
  Serial.println("⏹️  Измерения остановлены");
}
void measureAndDisplay() {
  int deviations[3][2] = {0};
  
  // Читаем текущие значения и вычисляем отклонения
  for (int pair = 0; pair < 3; pair++) {
    for (int sensor = 0; sensor < 2; sensor++) {
      int pinIndex = pair * 2 + sensor;
      
      // Усредняем несколько измерений для стабильности
      long sum = 0;
      for (int i = 0; i < 5; i++) {
        sum += analogRead(PHOTO_PINS[pinIndex]);
        delay(10);
      }
      int currentValue = sum / 5;
      
      deviations[pair][sensor] = currentValue - zeroValues[pair][sensor];
    }
  }
  
  // Выводим данные
  for (int pair = 0; pair < 3; pair++) {
    int avgDeviation = (deviations[pair][0] + deviations[pair][1]) / 2;
    float diameterChange = calculateDiameterChange(avgDeviation);
    
    String status = (abs(deviations[pair][0]) > 100 || abs(deviations[pair][1]) > 100) ? 
                   "⚠️  ОТКЛОНЕНИЕ" : "✅ OK";
    
    Serial.printf("%2d   | %+7d  | %+7d  | %+7.2f | %s\n",
                 pair + 1,
                 deviations[pair][0],
                 deviations[pair][1], 
                 diameterChange,
                 status.c_str());
  }
  Serial.println("-----|-----------|-----------|---------|-------");
}

float calculateDiameterChange(int deviation) {
  const float SENSITIVITY = 0.01; // мм/единицу (настройте под вашу систему)
  return deviation * SENSITIVITY;
}

void resetCalibration() {
  if (isMeasuring) {
    Serial.println("❌ Сначала остановите измерения (команда 's')");
    return;
  }
  
  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 2; j++) {
      zeroValues[i][j] = 0;
    }
  }
  isCalibrated = false;
  Serial.println("🔄 Калибровка сброшена");
}

void printCalibrationInfo() {
  Serial.println("\n📋 ИНФОРМАЦИЯ О КАЛИБРОВКЕ:");
  for (int pair = 0; pair < 3; pair++) {
    Serial.printf("Пара %d: датчик1=%d, датчик2=%d\n",
                 pair + 1, zeroValues[pair][0], zeroValues[pair][1]);
  }
}
