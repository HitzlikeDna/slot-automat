#include <SPI.h>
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

constexpr uint8_t PIN_NOISE = A0;

constexpr byte SYMBOL_COUNT = 6;
constexpr unsigned long BUTTON_DEBOUNCE_MS = 250;

const char *SYMBOL_NAME[SYMBOL_COUNT] = {
    "Sonne", "Kirsche", "Sieben", "Zitrone", "Orange", "Kleeblatt"};

Adafruit_ST7735 reels[3] = {
    Adafruit_ST7735(PIN_TFT_CS[0], PIN_TFT_DC, -1),
    Adafruit_ST7735(PIN_TFT_CS[1], PIN_TFT_DC, -1),
    Adafruit_ST7735(PIN_TFT_CS[2], PIN_TFT_DC, -1),
};

MFRC522 rfid(PIN_RC522_SS, PIN_RC522_RST);

unsigned long lastButtonAt = 0;

//Karten noch nicht gespeichert in eeprom
//08:22:46.516 -> Karte: 13 24 BB 94
//08:22:48.761 -> Karte: 63 30 9D 94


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

  rfid.PCD_Init();
  byte version = rfid.PCD_ReadRegister(MFRC522::VersionReg);
  if (version == 0x00 || version == 0xFF) {
    Serial.println(F("RC522 antwortet nicht"));
  } else {
    Serial.print(F("RC522 bereit, Version 0x"));
    Serial.println(version, HEX);
  }

  resetDisplays();

  for (byte i = 0; i < 3; i++) {
    reels[i].initR(INITR_BLACKTAB);
    reels[i].setRotation(0);
  }

  randomSeed(analogRead(PIN_NOISE) ^ (uint16_t)micros());

  showIdle();
  Serial.println(F("Knopf druecken fuer einen Dreh oder Karte auflegen"));
}

void loop() {
  if (digitalRead(PIN_BUTTON) == HIGH) {
    readCard();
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

void readCard() {
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) {
    return;
  }

  Serial.print(F("Karte: "));
  for (byte i = 0; i < rfid.uid.size; i++) {
    if (rfid.uid.uidByte[i] < 0x10) {
      Serial.print('0');
    }
    Serial.print(rfid.uid.uidByte[i], HEX);
    if (i + 1 < rfid.uid.size) {
      Serial.print(' ');
    }
  }
  Serial.println();

  rfid.PICC_HaltA();
}

void spin() {
  byte result[3];

  for (byte i = 0; i < 3; i++) {
    result[i] = (byte)random(SYMBOL_COUNT);
  }

  bool win = (result[0] == result[1] && result[1] == result[2]);

  for (byte i = 0; i < 3; i++) {
    Serial.print(SYMBOL_NAME[result[i]]);
    Serial.print(' ');
  }
  Serial.println(win ? F(" GEWONNEN") : F(" verloren"));

  for (byte i = 0; i < 3; i++) {
    showResult(i, result[i], win);
  }
}

void showResult(byte reel, byte symbol, bool win) {
  Adafruit_ST7735 &tft = reels[reel];

  tft.fillScreen(ST77XX_BLACK);
  drawSprite(tft, symbol);
  drawCentered(tft, win ? "GEWONNEN" : "VERLOREN", 2, tft.height() - 26,
               win ? ST77XX_GREEN : ST77XX_RED);
}

void showIdle() {
  for (byte i = 0; i < 3; i++) {
    reels[i].fillScreen(ST77XX_BLACK);
    drawCentered(reels[i], "SPIN", 2, reels[i].height() / 2 - 8, ST77XX_WHITE);
  }
}

void drawSprite(Adafruit_ST7735 &tft, byte symbol) {
  const int16_t cx = tft.width() / 2;
  const int16_t cy = (tft.height() - 34) / 2;

  switch (symbol) {
    case 0: drawSonne(tft, cx, cy); break;
    case 1: drawKirsche(tft, cx, cy); break;
    case 2: drawSieben(tft, cx, cy); break;
    case 3: drawZitrone(tft, cx, cy); break;
    case 4: drawOrange(tft, cx, cy); break;
    default: drawKleeblatt(tft, cx, cy); break;
  }
}

void drawSonne(Adafruit_ST7735 &tft, int16_t cx, int16_t cy) {
  tft.fillCircle(cx, cy, 22, ST77XX_YELLOW);

  for (byte i = 0; i < 8; i++) {
    float a = i * (PI / 4.0);
    tft.drawLine(cx + (int16_t)(cos(a) * 28), cy + (int16_t)(sin(a) * 28),
                 cx + (int16_t)(cos(a) * 40), cy + (int16_t)(sin(a) * 40),
                 ST77XX_YELLOW);
  }
}

void drawKirsche(Adafruit_ST7735 &tft, int16_t cx, int16_t cy) {
  tft.fillCircle(cx - 20, cy + 18, 20, ST77XX_RED);
  tft.fillCircle(cx + 20, cy + 24, 16, ST77XX_RED);
  tft.drawLine(cx - 20, cy + 18, cx + 4, cy - 34, ST77XX_GREEN);
  tft.drawLine(cx + 20, cy + 24, cx + 4, cy - 34, ST77XX_GREEN);
}

void drawSieben(Adafruit_ST7735 &tft, int16_t cx, int16_t cy) {
  tft.setTextColor(ST77XX_RED);
  tft.setTextSize(8);
  tft.setCursor(cx - 22, cy - 28);
  tft.print('7');
}

void drawZitrone(Adafruit_ST7735 &tft, int16_t cx, int16_t cy) {
  tft.fillRoundRect(cx - 34, cy - 20, 68, 40, 20, ST77XX_YELLOW);
  tft.fillTriangle(cx - 32, cy - 6, cx - 32, cy + 6, cx - 43, cy, ST77XX_YELLOW);
  tft.fillTriangle(cx + 32, cy - 6, cx + 32, cy + 6, cx + 43, cy, ST77XX_YELLOW);
  tft.fillTriangle(cx + 39, cy - 4, cx + 58, cy - 18, cx + 46, cy + 1, ST77XX_GREEN);
}

void drawOrange(Adafruit_ST7735 &tft, int16_t cx, int16_t cy) {
  tft.fillCircle(cx, cy + 4, 30, ST77XX_ORANGE);
  tft.drawLine(cx, cy - 26, cx + 2, cy - 38, ST77XX_GREEN);
  tft.fillTriangle(cx + 2, cy - 34, cx + 22, cy - 40, cx + 14, cy - 28, ST77XX_GREEN);
}

void drawKleeblatt(Adafruit_ST7735 &tft, int16_t cx, int16_t cy) {
  tft.fillCircle(cx - 15, cy - 23, 15, ST77XX_GREEN);
  tft.fillCircle(cx + 15, cy - 23, 15, ST77XX_GREEN);
  tft.fillCircle(cx - 15, cy + 7, 15, ST77XX_GREEN);
  tft.fillCircle(cx + 15, cy + 7, 15, ST77XX_GREEN);
  tft.drawLine(cx, cy + 20, cx + 8, cy + 44, ST77XX_GREEN);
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
