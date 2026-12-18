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

constexpr uint8_t PIN_NOISE = A0;

constexpr byte SYMBOL_COUNT = 6;
constexpr unsigned long BUTTON_DEBOUNCE_MS = 250;
constexpr unsigned long CARD_POLL_MS = 200;

constexpr long START_CREDITS = 100000;
constexpr long BET = 500;
constexpr long WIN_FACTOR = 3;

struct CardSlot {
  byte uidSize;
  byte uid[10];
  long credits;
};

constexpr int EEPROM_STAMP_ADDR = 0;
constexpr int EEPROM_CARDS_ADDR = 4;
constexpr byte MAX_CARDS = 200;

const char *SYMBOL_NAME[SYMBOL_COUNT] = {
    "Sonne", "Kirsche", "Sieben", "Zitrone", "Orange", "Kleeblatt"};

Adafruit_ST7735 reels[3] = {
    Adafruit_ST7735(PIN_TFT_CS[0], PIN_TFT_DC, -1),
    Adafruit_ST7735(PIN_TFT_CS[1], PIN_TFT_DC, -1),
    Adafruit_ST7735(PIN_TFT_CS[2], PIN_TFT_DC, -1),
};

MFRC522 rfid(PIN_RC522_SS, PIN_RC522_RST);

unsigned long lastButtonAt = 0;
unsigned long lastCardPollAt = 0;

bool hasPlayer = false;
byte playerUid[10];
byte playerUidSize = 0;
int playerSlot = -1;
long credits = 0;

void setup() {
  Serial.begin(115200);

  pinMode(PIN_BUTTON, INPUT_PULLUP);

  pinMode(PIN_RC522_SS, OUTPUT);
  digitalWrite(PIN_RC522_SS, HIGH);

  for (byte i = 0; i < 3; i++) {
    pinMode(PIN_TFT_CS[i], OUTPUT);
    digitalWrite(PIN_TFT_CS[i], HIGH);
  }

  prepareStorage();

  SPI.begin();

  resetReader();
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
  Serial.println(F("Karte auflegen"));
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
  play();

  while (digitalRead(PIN_BUTTON) == LOW) {
    delay(10);
  }
  lastButtonAt = millis();
}

void readCard() {
  if (millis() - lastCardPollAt < CARD_POLL_MS) {
    return;
  }
  lastCardPollAt = millis();

  if (!readUid() || isPlayerCard()) {
    return;
  }

  Serial.print(F("Karte: "));
  printUid();
  loadPlayer();
  showIdle();
}

bool readUid() {
  rfid.PCD_WriteRegister(MFRC522::TxModeReg, 0x00);
  rfid.PCD_WriteRegister(MFRC522::RxModeReg, 0x00);
  rfid.PCD_WriteRegister(MFRC522::ModWidthReg, 0x26);

  byte atqa[2];
  byte atqaSize = sizeof(atqa);
  MFRC522::StatusCode status = rfid.PICC_WakeupA(atqa, &atqaSize);
  if (status != MFRC522::STATUS_OK && status != MFRC522::STATUS_COLLISION) {
    return false;
  }
  if (!rfid.PICC_ReadCardSerial()) {
    return false;
  }
  rfid.PICC_HaltA();
  return true;
}

void resetReader() {
  pinMode(PIN_RC522_RST, OUTPUT);
  digitalWrite(PIN_RC522_RST, LOW);
  delay(10);
  digitalWrite(PIN_RC522_RST, HIGH);
  delay(50);
  rfid.PCD_Init();
}

bool isPlayerCard() {
  return hasPlayer && rfid.uid.size == playerUidSize &&
         memcmp(rfid.uid.uidByte, playerUid, playerUidSize) == 0;
}

bool playerCardPresent() {
  for (byte attempt = 0; attempt < 6; attempt++) {
    if (attempt == 3) {
      resetReader();
    }
    if (readUid() && isPlayerCard()) {
      return true;
    }
  }
  return false;
}

void loadPlayer() {
  int slot = findSlot(rfid.uid.uidByte, rfid.uid.size);
  bool known = slot >= 0;

  if (!known) {
    slot = findSlot(nullptr, 0);
    if (slot < 0) {
      Serial.println(F(" Kartenspeicher voll"));
      hasPlayer = false;
      return;
    }
    CardSlot card;
    card.uidSize = rfid.uid.size;
    memcpy(card.uid, rfid.uid.uidByte, card.uidSize);
    card.credits = START_CREDITS;
    EEPROM.put(slotAddr(slot), card);
  }

  CardSlot card;
  EEPROM.get(slotAddr(slot), card);

  hasPlayer = true;
  playerSlot = slot;
  playerUidSize = rfid.uid.size;
  memcpy(playerUid, rfid.uid.uidByte, playerUidSize);
  credits = card.credits;

  Serial.print(known ? F(" Spieler zurueck, Guthaben ") : F(" neuer Spieler, Guthaben "));
  Serial.println(credits);
}

void saveCredits() {
  CardSlot card;
  EEPROM.get(slotAddr(playerSlot), card);
  card.credits = credits;
  EEPROM.put(slotAddr(playerSlot), card);
}

int slotAddr(int slot) {
  return EEPROM_CARDS_ADDR + slot * (int)sizeof(CardSlot);
}

int findSlot(const byte *uid, byte uidSize) {
  for (int i = 0; i < MAX_CARDS; i++) {
    CardSlot card;
    EEPROM.get(slotAddr(i), card);
    if (card.uidSize == uidSize && (uidSize == 0 || memcmp(card.uid, uid, uidSize) == 0)) {
      return i;
    }
  }
  return -1;
}

uint32_t buildStamp() {
  const char *text = __DATE__ " " __TIME__;
  uint32_t hash = 2166136261UL;
  while (*text) {
    hash ^= (byte)*text++;
    hash *= 16777619UL;
  }
  return hash;
}

void prepareStorage() {
  uint32_t stored;
  EEPROM.get(EEPROM_STAMP_ADDR, stored);
  bool buttonHeld = digitalRead(PIN_BUTTON) == LOW;
  if (stored == buildStamp() && !buttonHeld) {
    return;
  }

  for (int i = 0; i < MAX_CARDS; i++) {
    EEPROM.update(slotAddr(i), 0);
  }
  EEPROM.put(EEPROM_STAMP_ADDR, buildStamp());
  Serial.println(F("Neuer Sketch, alle Guthaben zurueckgesetzt"));
}

void printUid() {
  for (byte i = 0; i < rfid.uid.size; i++) {
    if (rfid.uid.uidByte[i] < 0x10) {
      Serial.print('0');
    }
    Serial.print(rfid.uid.uidByte[i], HEX);
    if (i + 1 < rfid.uid.size) {
      Serial.print(' ');
    }
  }
}

void play() {
  if (!hasPlayer || !playerCardPresent()) {
    hasPlayer = false;
    Serial.println(F("Keine Karte aufgelegt"));
    showMessage("KARTE", "AUFLEGEN");
    return;
  }

  if (credits < BET) {
    Serial.print(F("Guthaben reicht nicht: "));
    Serial.println(credits);
    showMessage("KEIN", "GUTHABEN");
    return;
  }

  credits -= BET;
  bool win = spin();
  long prize = win ? BET * WIN_FACTOR : 0;
  credits += prize;
  saveCredits();

  Serial.print(F("Einsatz "));
  Serial.print(BET);
  Serial.print(F(", Gewinn "));
  Serial.print(prize);
  Serial.print(F(", Guthaben "));
  Serial.println(credits);

  drawCredits();
}

bool spin() {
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

  return win;
}

void showResult(byte reel, byte symbol, bool win) {
  Adafruit_ST7735 &tft = reels[reel];

  tft.fillScreen(ST77XX_BLACK);
  drawSprite(tft, symbol);
  drawCentered(tft, win ? "GEWONNEN" : "VERLOREN", 2, tft.height() - 30,
               win ? ST77XX_GREEN : ST77XX_RED);
}

void showIdle() {
  if (!hasPlayer) {
    showMessage("KARTE", "AUFLEGEN");
    return;
  }

  for (byte i = 0; i < 3; i++) {
    reels[i].fillScreen(ST77XX_BLACK);
    drawCentered(reels[i], "SPIN", 2, reels[i].height() / 2 - 8, ST77XX_WHITE);
  }
  drawCredits();
}

void showMessage(const char *top, const char *bottom) {
  for (byte i = 0; i < 3; i++) {
    reels[i].fillScreen(ST77XX_BLACK);
    drawCentered(reels[i], top, 2, reels[i].height() / 2 - 20, ST77XX_WHITE);
    drawCentered(reels[i], bottom, 2, reels[i].height() / 2 + 4, ST77XX_WHITE);
  }
  if (hasPlayer) {
    drawCredits();
  }
}

void drawCredits() {
  Adafruit_ST7735 &tft = reels[1];
  char text[20];
  snprintf(text, sizeof(text), "Credits %ld", credits);
  tft.fillRect(0, tft.height() - 10, tft.width(), 10, ST77XX_BLACK);
  drawCentered(tft, text, 1, tft.height() - 9, ST77XX_YELLOW);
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
