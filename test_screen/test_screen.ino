#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>

#define TFT_CS   5
#define TFT_RST  4  
#define TFT_DC   2

Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);

// Переменные времени
int hours = 0;
int minutes = 0;
int seconds = 0;
bool timeReceived = false;

unsigned long previousMillis = 0;
const long interval = 1000; // 1 секунда

void setup() {
  Serial.begin(115200);
  
  // Инициализация дисплея
  delay(500);
  pinMode(TFT_RST, OUTPUT);
  digitalWrite(TFT_RST, HIGH);
  delay(100);
  digitalWrite(TFT_RST, LOW);
  delay(150);
  digitalWrite(TFT_RST, HIGH);
  delay(250);
  
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(1); // Горизонтальная ориентация
  tft.fillScreen(ST77XX_BLACK);
  
  // Рисуем статичные элементы
  drawStaticElements();
  
  Serial.println("MOSCOW TIME CLOCK READY");
  Serial.println("Send initial time as HH:MM:SS");
  Serial.println("Example: 14:30:00");
  
  // Показываем инструкцию на экране
  showInstructions();
}

void drawStaticElements() {
  // Заголовок - Москва
  tft.setTextSize(2);
  tft.setTextColor(ST77XX_CYAN);
  tft.setCursor(20, 10);
  tft.println("MOSCOW");
  tft.setCursor(35, 30);
  tft.println("TIME");
  
  // Разделительная линия
  tft.drawFastHLine(10, 55, 108, ST77XX_WHITE);
}

void showInstructions() {
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(5, 70);
  tft.println("Send time via");
  tft.setCursor(5, 80);
  tft.println("Serial Monitor:");
  tft.setCursor(5, 90);
  tft.println("HH:MM:SS");
  tft.setCursor(5, 100);
  tft.println("Example: 14:30:00");
}

void parseTime(String timeStr) {
  // Парсим строку формата "HH:MM:SS"
  if (timeStr.length() == 8) {
    hours = timeStr.substring(0, 2).toInt();
    minutes = timeStr.substring(3, 5).toInt();
    seconds = timeStr.substring(6, 8).toInt();
    timeReceived = true;
    
    // Очищаем экран от инструкций
    tft.fillRect(0, 60, 128, 100, ST77XX_BLACK);
    tft.drawFastHLine(10, 55, 108, ST77XX_WHITE);
    
    Serial.print("Time set to: ");
    Serial.print(hours);
    Serial.print(":");
    Serial.print(minutes);
    Serial.print(":");
    Serial.println(seconds);
  }
}

void updateTime() {
  seconds++;
  if (seconds >= 60) {
    seconds = 0;
    minutes++;
    if (minutes >= 60) {
      minutes = 0;
      hours++;
      if (hours >= 24) {
        hours = 0;
      }
    }
  }
}

void displayTime() {
  // Часы - крупно в центре
  tft.setTextSize(4);
  tft.setTextColor(ST77XX_YELLOW);
  tft.setCursor(25, 70);
  if (hours < 10) tft.print("0");
  tft.print(hours);
  
  // Двоеточие (мигающее)
  tft.setCursor(65, 70);
  tft.print(":");
  
  // Минуты
  tft.setTextColor(ST77XX_GREEN);
  tft.setCursor(85, 70);
  if (minutes < 10) tft.print("0");
  tft.print(minutes);
  
  // Секунды - под основным временем
  tft.setTextSize(2);
  tft.setTextColor(ST77XX_MAGENTA);
  tft.setCursor(55, 115);
  if (seconds < 10) tft.print("0");
  tft.print(seconds);
}

void loop() {
  // Чтение начального времени из Serial
  if (!timeReceived && Serial.available()) {
    String input = Serial.readStringUntil('\n');
    input.trim();
    
    if (input.length() == 8 && input.indexOf(':') != -1) {
      parseTime(input);
    }
  }
  
  // Если время получено - обновляем его каждую секунду
  if (timeReceived) {
    unsigned long currentMillis = millis();
    
    if (currentMillis - previousMillis >= interval) {
      previousMillis = currentMillis;
      
      updateTime();
      displayTime();
      
      // Мигание двоеточия
      static bool colonVisible = true;
      tft.setTextSize(4);
      tft.setTextColor(ST77XX_WHITE);
      tft.setCursor(65, 70);
      tft.print(colonVisible ? ":" : " ");
      colonVisible = !colonVisible;
    }
  }
}
