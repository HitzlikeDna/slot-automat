#include <SPI.h>
#include <EEPROM.h>
#include <MFRC522.h>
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

const char REEL_LETTER[3] = {'L', 'M', 'R'};

Adafruit_ST7735 reels[3] = {
    Adafruit_ST7735(PIN_TFT_CS[0], PIN_TFT_DC, -1),
    Adafruit_ST7735(PIN_TFT_CS[1], PIN_TFT_DC, -1),
    Adafruit_ST7735(PIN_TFT_CS[2], PIN_TFT_DC, -1),
};

void setup() {
  Serial.begin(115200);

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
    reels[i].fillScreen(ST77XX_BLACK);
  }

  Serial.print(F("Aufloesung: "));
  Serial.print(reels[0].width());
  Serial.print('x');
  Serial.println(reels[0].height());

  for (byte i = 0; i < 3; i++) {
    drawLetter(i, REEL_LETTER[i]);
  }
}

void loop() {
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

void drawLetter(byte reel, char letter) {
  Adafruit_ST7735 &tft = reels[reel];

  const byte size = 10;
  const int16_t width = 6 * size;
  const int16_t height = 8 * size;

  tft.fillScreen(ST77XX_BLACK);
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(size);
  tft.setCursor((tft.width() - width) / 2, (tft.height() - height) / 2);
  tft.print(letter);
}
