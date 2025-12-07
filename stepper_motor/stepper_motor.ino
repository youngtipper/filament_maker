/*
 * АВТОМАТИЧЕСКАЯ ДИАГНОСТИКА
 * Запускает все тесты автоматически
 */

#define STEP_PIN     27
#define DIR_PIN      14
#define ENABLE_PIN   12
#define LED_BUILTIN  2

void setup() {
  Serial.begin(115200);
  delay(3000);  // Даем время открыть Serial Monitor
  
  pinMode(STEP_PIN, OUTPUT);
  pinMode(DIR_PIN, OUTPUT);
  pinMode(ENABLE_PIN, OUTPUT);
  pinMode(LED_BUILTIN, OUTPUT);
  
  Serial.println("\n\nАВТОМАТИЧЕСКАЯ ДИАГНОСТИКА НАЧИНАЕТСЯ...\n");
  Serial.println("==========================================");
}

void loop() {
  // Тест 0: Инициализация
  Serial.println("\n[ТЕСТ 0] Проверка ESP32...");
  for(int i = 0; i < 5; i++) {
    digitalWrite(LED_BUILTIN, HIGH);
    delay(200);
    digitalWrite(LED_BUILTIN, LOW);
    delay(200);
  }
  Serial.println("✓ ESP32 работает");
  delay(1000);
  
  // Тест 1: Проверка пина ENABLE
  Serial.println("\n[ТЕСТ 1] Проверка пина ENABLE (D12)...");
  digitalWrite(ENABLE_PIN, HIGH);
  Serial.println("ENABLE установлен в HIGH (драйвер ВЫКЛЮЧЕН)");
  delay(1000);
  digitalWrite(ENABLE_PIN, LOW);
  Serial.println("ENABLE установлен в LOW (драйвер ВКЛЮЧЕН)");
  delay(1000);
  digitalWrite(ENABLE_PIN, HIGH);
  Serial.println("✓ Контроль ENABLE работает");
  delay(1000);
  
  // Тест 2: Проверка пина DIR
  Serial.println("\n[ТЕСТ 2] Проверка пина DIR (D14)...");
  digitalWrite(DIR_PIN, HIGH);
  Serial.println("DIR установлен в HIGH (вперед)");
  delay(1000);
  digitalWrite(DIR_PIN, LOW);
  Serial.println("DIR установлен в LOW (назад)");
  delay(1000);
  Serial.println("✓ Контроль DIR работает");
  delay(1000);
  
  // Тест 3: Проверка STEP без питания двигателя
  Serial.println("\n[ТЕСТ 3] Проверка STEP (D27) БЕЗ питания 9V...");
  Serial.println("Отправляю 10 импульсов на STEP...");
  for(int i = 1; i <= 10; i++) {
    digitalWrite(STEP_PIN, HIGH);
    delay(10);
    digitalWrite(STEP_PIN, LOW);
    delay(200);
    Serial.print("Импульс ");
    Serial.println(i);
  }
  Serial.println("✓ Сигнал STEP генерируется");
  delay(1000);
  
  // Тест 4: Включение драйвера
  Serial.println("\n[ТЕСТ 4] Подключите питание 9V и нажмите любую клавишу");
  while(!Serial.available()) {
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
    delay(200);
  }
  Serial.read(); // Очищаем буфер
  Serial.println("✓ Питание подключено");
  delay(1000);
  
  // Тест 5: Блокировка двигателя
  Serial.println("\n[ТЕСТ 5] Проверка блокировки двигателя...");
  digitalWrite(ENABLE_PIN, LOW);  // Включаем драйвер
  digitalWrite(DIR_PIN, HIGH);
  Serial.println("Драйвер ВКЛЮЧЕН. Попробуйте провернуть мотор рукой.");
  Serial.println("Должно быть сопротивление! Жду 5 секунд...");
  delay(5000);
  Serial.println("✓ Драйвер включен и держит мотор");
  delay(1000);
  
  // Тест 6: Один шаг
  Serial.println("\n[ТЕСТ 6] Делаем ОДИН шаг...");
  digitalWrite(STEP_PIN, HIGH);
  delay(100);
  digitalWrite(STEP_PIN, LOW);
  Serial.println("Сделали один шаг. Слышали щелчок? (y/n в Serial)");
  waitForResponse();
  delay(1000);
  
  // Тест 7: Медленное вращение
  Serial.println("\n[ТЕСТ 7] Медленное вращение (5 секунд)...");
  Serial.println("Наблюдайте за мотором...");
  unsigned long startTime = millis();
  while(millis() - startTime < 5000) {
    digitalWrite(STEP_PIN, HIGH);
    delayMicroseconds(50);
    digitalWrite(STEP_PIN, LOW);
    delay(500);  // 1 шаг каждые 500ms = очень медленно
  }
  Serial.println("✓ Медленное вращение завершено");
  delay(1000);
  
  // Тест 8: Быстрое вращение
  Serial.println("\n[ТЕСТ 8] Быстрое вращение (3 секунды)...");
  startTime = millis();
  while(millis() - startTime < 3000) {
    digitalWrite(STEP_PIN, HIGH);
    delayMicroseconds(50);
    digitalWrite(STEP_PIN, LOW);
    delayMicroseconds(2000);  // 1 шаг каждые 2ms = быстро
  }
  Serial.println("✓ Быстрое вращение завершено");
  delay(1000);
  
  // Тест 9: Смена направления
  Serial.println("\n[ТЕСТ 9] Проверка смены направления...");
  digitalWrite(DIR_PIN, HIGH);
  Serial.println("Направление: ВПЕРЕД (2 секунды)");
  startTime = millis();
  while(millis() - startTime < 2000) {
    digitalWrite(STEP_PIN, HIGH);
    delayMicroseconds(50);
    digitalWrite(STEP_PIN, LOW);
    delayMicroseconds(3000);
  }
  
  digitalWrite(DIR_PIN, LOW);
  Serial.println("Направление: НАЗАД (2 секунды)");
  startTime = millis();
  while(millis() - startTime < 2000) {
    digitalWrite(STEP_PIN, HIGH);
    delayMicroseconds(50);
    digitalWrite(STEP_PIN, LOW);
    delayMicroseconds(3000);
  }
  Serial.println("✓ Смена направления работает");
  
  // Завершение
  Serial.println("\n\n==========================================");
  Serial.println("ДИАГНОСТИКА ЗАВЕРШЕНА!");
  Serial.println("==========================================");
  Serial.println("\nБезопасное выключение...");
  digitalWrite(ENABLE_PIN, HIGH);  // Выключаем драйвер
  digitalWrite(STEP_PIN, LOW);
  digitalWrite(DIR_PIN, LOW);
  
  // Мигаем завершение
  for(int i = 0; i < 10; i++) {
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
    delay(100);
  }
  
  Serial.println("\nОтправьте 'r' для повторения тестов");
  while(1) {
    if(Serial.available() && Serial.read() == 'r') {
      setup();
      return;
    }
    delay(100);
  }/*
 * Тест разных режимов микрошагов
 * Меняйте перемычки MS1,MS2,MS3 согласно инструкции
 */

#define STEP_PIN     27
#define DIR_PIN      14
#define ENABLE_PIN   12

void setup() {
  Serial.begin(115200);
  delay(2000);
  
  pinMode(STEP_PIN, OUTPUT);
  pinMode(DIR_PIN, OUTPUT);
  pinMode(ENABLE_PIN, OUTPUT);
  
  digitalWrite(ENABLE_PIN, LOW);
  digitalWrite(DIR_PIN, HIGH);
  
  Serial.println("\n=== ТЕСТ РЕЖИМОВ МИКРОШАГОВ ===");
  Serial.println("Установите перемычки и нажмите соответствующую цифру:");
  Serial.println("0: FULL STEP    (MS1=OFF, MS2=OFF, MS3=OFF)");
  Serial.println("1: HALF STEP    (MS1=ON,  MS2=OFF, MS3=OFF)");
  Serial.println("2: 1/4 STEP     (MS1=OFF, MS2=ON,  MS3=OFF)");
  Serial.println("3: 1/8 STEP     (MS1=ON,  MS2=ON,  MS3=OFF)");
  Serial.println("4: 1/16 STEP    (MS1=ON,  MS2=ON,  MS3=ON)");
  Serial.println("\nСейчас двигатель стоит на месте.");
  Serial.println("Установите режим и нажмите цифру для теста.");
}

void loop() {
  if(Serial.available()) {
    char mode = Serial.read();
    
    Serial.print("\nВыбран режим: ");
    
    switch(mode) {
      case '0':
        Serial.println("FULL STEP (200 шагов/оборот)");
        testMode(200, 200);  // 200 шагов, медленно
        break;
        
      case '1':
        Serial.println("HALF STEP (400 шагов/оборот)");
        testMode(400, 100);
        break;
        
      case '2':
        Serial.println("1/4 STEP (800 шагов/оборот)");
        testMode(800, 50);
        break;
        
      case '3':
        Serial.println("1/8 STEP (1600 шагов/оборот)");
        testMode(1600, 25);
        break;
        
      case '4':
        Serial.println("1/16 STEP (3200 шагов/оборот)");
        testMode(3200, 10);
        break;
    }
    
    Serial.println("\nГотово! Выберите следующий режим (0-4):");
  }
}

void testMode(int stepsPerRev, int delayBetweenSteps) {
  Serial.print("Делаю ");
  Serial.print(stepsPerRev);
  Serial.println(" шагов (1 полный оборот)...");
  
  for(int i = 1; i <= stepsPerRev; i++) {
    digitalWrite(STEP_PIN, HIGH);
    delayMicroseconds(50);
    digitalWrite(STEP_PIN, LOW);
    delay(delayBetweenSteps);  // Задержка между шагами
    
    if(i % (stepsPerRev/10) == 0) {
      Serial.print("Прогресс: ");
      Serial.print((i * 100) / stepsPerRev);
      Serial.println("%");
    }
  }
  
  Serial.println("✓ Оборот завершен!");
}
}

void waitForResponse() {
  unsigned long startWait = millis();
  while(millis() - startWait < 10000) {
    if(Serial.available()) {
      char response = Serial.read();
      if(response == 'y' || response == 'Y') {
        Serial.println("Отлично! Двигатель реагирует.");
        return;
      } else if(response == 'n' || response == 'N') {
        Serial.println("Проблема: двигатель не делает шаги.");
        Serial.println("Проверьте: ток на A4988, питание 9V, обмотки мотора");
        return;
      }
    }
    delay(100);
  }
  Serial.println("(таймаут, продолжаем)");
}
