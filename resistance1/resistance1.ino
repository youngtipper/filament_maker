// Константы для вашей схемы
const int analogPin = 36;      
const int knownResistor = 100000;  // Известный резистор 100 кОм (100000 Ом)
const float Vref = 3.3;        // Опорное напряжение

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);    // Установка разрешения АЦП (0-4095)
  analogSetAttenuation(ADC_11db); // Установка ослабления для лучшего диапазона
  
  Serial.println("Измерение сопротивления с ESP32");
  Serial.println("Резистор 100 кОм | Пин GPIO34");
  Serial.println("-------------------------------");
}

void loop() {
  // Чтение аналогового значения
  int adcValue = analogRead(analogPin);
  
  // Преобразование в напряжение
  float voltage = (adcValue * Vref) / 4095.0;
  
  // Расчет сопротивления измеряемого резистора
  float unknownResistance = 0;
  
  if (voltage > 0.01 && voltage < 3.29) {
    unknownResistance = knownResistor * (Vref - voltage) / voltage;
  } else if (voltage >= 3.29) {
    unknownResistance = 10000000;  // Очень большое сопротивление (обрыв)
  } else {
    unknownResistance = 0;  // Короткое замыкание
  }
  
  // Вывод результатов
  Serial.print("ADC: ");
  Serial.print(adcValue);
  Serial.print(" | Напряжение: ");
  Serial.print(voltage, 3);
  Serial.print("V | Сопротивление: ");
  
  // Форматированный вывод сопротивления
  if (unknownResistance >= 1000000) {
    Serial.print(unknownResistance / 1000000, 3);
    Serial.println(" MΩ");
  } else if (unknownResistance >= 1000) {
    Serial.print(unknownResistance / 1000, 2);
    Serial.println(" kΩ");
  } else {
    Serial.print(unknownResistance, 0);
    Serial.println(" Ω");
  }
  
  delay(1000);
}
