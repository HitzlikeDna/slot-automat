#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

constexpr uint8_t PIN_RC522_SS = 53;
constexpr uint8_t PIN_RC522_RST = 5;

constexpr uint8_t PIN_TFT_DC = 40;
constexpr uint8_t PIN_TFT_RST = 41;
constexpr uint8_t PIN_TFT_CS[3] = {42, 43, 44};

constexpr uint8_t PIN_BUTTON = 2;
constexpr uint8_t PIN_LED_OK = 6;
constexpr uint8_t PIN_LED_BAD = 7;
constexpr uint8_t PIN_BUZZER = 8;

constexpr uint8_t PIN_NOISE = A0;

constexpr byte SYMBOL_COUNT = 6;
constexpr unsigned long BUTTON_DEBOUNCE_MS = 250;

Adafruit_ST7735 reels[3] = {
    Adafruit_ST7735(PIN_TFT_CS[0], PIN_TFT_DC, -1),
    Adafruit_ST7735(PIN_TFT_CS[1], PIN_TFT_DC, -1),
    Adafruit_ST7735(PIN_TFT_CS[2], PIN_TFT_DC, -1),
};

unsigned long lastButtonAt = 0;

void setup() {
  Serial.begin(115200);

  pinMode(PIN_BUTTON, INPUT_PULLUP);

  pinMode(PIN_RC522_SS, OUTPUT);
  digitalWrite(PIN_RC522_SS, HIGH);

  for (byte i = 0; i < 3; i++) {
    pinMode(PIN_TFT_CS[i], OUTPUT);
    digitalWrite(PIN_TFT_CS[i], HIGH);
  }

  SPI.begin();

  resetDisplays();

  for (byte i = 0; i < 3; i++) {
    reels[i].initR(INITR_BLACKTAB);
    reels[i].setRotation(0);
  }

  randomSeed(analogRead(PIN_NOISE) ^ (uint16_t)micros());

  showIdle();
  Serial.println(F("Knopf druecken fuer einen Dreh"));
}

void loop() {
  if (digitalRead(PIN_BUTTON) == HIGH) {
    return;
  }

  if (millis() - lastButtonAt < BUTTON_DEBOUNCE_MS) {
    return;
  }

  lastButtonAt = millis();
  spin();

  while (digitalRead(PIN_BUTTON) == LOW) {
    delay(10);
  }
  lastButtonAt = millis();
}

void spin() {
  byte result[3];

  for (byte i = 0; i < 3; i++) {
    result[i] = (byte)random(SYMBOL_COUNT);
  }

  bool win = (result[0] == result[1] && result[1] == result[2]);

  Serial.print(result[0]);
  Serial.print(' ');
  Serial.print(result[1]);
  Serial.print(' ');
  Serial.print(result[2]);
  Serial.println(win ? F("  GEWONNEN") : F("  verloren"));

  for (byte i = 0; i < 3; i++) {
    showResult(i, result[i], win);
  }
}

void showResult(byte reel, byte value, bool win) {
  Adafruit_ST7735 &tft = reels[reel];

  const uint16_t color = win ? ST77XX_GREEN : ST77XX_RED;
  const char *verdict = win ? "GEWONNEN" : "VERLOREN";

  char number[2] = {(char)('0' + value), '\0'};

  tft.fillScreen(ST77XX_BLACK);
  drawCentered(tft, number, 8, 30, ST77XX_WHITE);
  drawCentered(tft, verdict, 1, 110, color);
}

void showIdle() {
  for (byte i = 0; i < 3; i++) {
    reels[i].fillScreen(ST77XX_BLACK);
    drawCentered(reels[i], "SPIN", 2, reels[i].height() / 2 - 8, ST77XX_WHITE);
  }
}

void drawCentered(Adafruit_ST7735 &tft, const char *text, byte size, int16_t y, uint16_t color) {
  tft.setTextColor(color);
  tft.setTextSize(size);

  int16_t width = (int16_t)strlen(text) * 6 * size;
  int16_t x = (tft.width() - width) / 2;

  tft.setCursor(x < 0 ? 0 : x, y);
  tft.print(text);
}

void resetDisplays() {
  pinMode(PIN_TFT_RST, OUTPUT);
  digitalWrite(PIN_TFT_RST, HIGH);
  delay(20);
  digitalWrite(PIN_TFT_RST, LOW);
  delay(20);
  digitalWrite(PIN_TFT_RST, HIGH);
  delay(150);
}
