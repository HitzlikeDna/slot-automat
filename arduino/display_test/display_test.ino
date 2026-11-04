/*
 * Display-Test - EIN ST7735 allein, ohne RC522 und ohne Spiellogik
 * ----------------------------------------------------------------
 * Damit pruefst du Verkabelung, Spannungsversorgung und Farbeinstellung eines
 * einzelnen Displays, bevor du drei davon in den Automaten baust. Findet der
 * Sketch das Display nicht, siehst du das sofort - und nicht erst, wenn du
 * stundenlang die Spiellogik verdaechtigst.
 *
 * Verkabelung (nur dieses eine Display)
 *   SCK / SCL  -> Mega 52
 *   SDA / MOSI -> Mega 51
 *   RES / RST  -> Mega 41
 *   DC  / A0   -> Mega 40
 *   CS         -> Mega 42
 *   VCC        -> 3.3V vom AMS1117 (NICHT vom 3V3-Pin des Mega)
 *   GND        -> GND, gemeinsam mit dem Mega und dem Regler
 *   BLK / LED  -> 3.3V
 *
 * Die Signalleitungen SCK, MOSI, RES, DC und CS brauchen einen Pegelwandler
 * oder Spannungsteiler, falls dein Modul keinen an Bord hat.
 *
 * Was der Test zeigt, der Reihe nach:
 *   1. Vollbild Rot, Gruen, Blau, Weiss  - Farben und Kontakt der Datenleitung
 *   2. Ein Rahmen bis an den Rand        - Aufloesung und Versatz stimmen
 *   3. Die sechs Spielsymbole nacheinander
 *
 * Sind Rot und Blau vertauscht, ist die Tab-Variante falsch: unten
 * INITR_BLACKTAB gegen INITR_GREENTAB oder INITR_REDTAB tauschen.
 * Sieht alles negativ aus, INVERT_COLORS auf true setzen.
 */

#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

constexpr uint8_t PIN_TFT_CS = 42;
constexpr uint8_t PIN_TFT_DC = 40;
constexpr uint8_t PIN_TFT_RST = 41;

// Beim ersten Lauf so lassen. Nur aendern, wenn die Farben nicht stimmen.
#define TAB_VARIANT INITR_BLACKTAB
constexpr bool INVERT_COLORS = false;

constexpr byte SYMBOL_COUNT = 6;

Adafruit_ST7735 tft(PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println(F("Display-Test startet"));

  pinMode(PIN_TFT_CS, OUTPUT);
  digitalWrite(PIN_TFT_CS, HIGH);

  SPI.begin();
  tft.initR(TAB_VARIANT);
  tft.setRotation(0);

  if (INVERT_COLORS) {
    tft.invertDisplay(true);
  }

  Serial.print(F("Aufloesung laut Bibliothek: "));
  Serial.print(tft.width());
  Serial.print('x');
  Serial.println(tft.height());
  Serial.println(F("Erwartet werden 128x160."));
}

void loop() {
  colorTest();
  borderTest();
  symbolTest();
}

/**
 * Vier Vollbilder. Bleibt das Display schwarz, kommt entweder keine Spannung
 * an oder eine Datenleitung sitzt falsch.
 */
void colorTest() {
  const uint16_t colors[4] = {ST77XX_RED, ST77XX_GREEN, ST77XX_BLUE, ST77XX_WHITE};
  const char *names[4] = {"Rot", "Gruen", "Blau", "Weiss"};

  for (byte i = 0; i < 4; i++) {
    Serial.print(F("Vollbild "));
    Serial.println(names[i]);
    tft.fillScreen(colors[i]);
    delay(700);
  }
}

/**
 * Rahmen genau auf der aeussersten Pixelreihe. Ist er an einer Seite
 * abgeschnitten oder liegt versetzt, passt die Tab-Variante nicht.
 */
void borderTest() {
  Serial.println(F("Rahmen - muss an allen vier Seiten sichtbar sein"));

  tft.fillScreen(ST77XX_BLACK);
  tft.drawRect(0, 0, tft.width(), tft.height(), ST77XX_WHITE);
  tft.drawRect(1, 1, tft.width() - 2, tft.height() - 2, ST77XX_YELLOW);

  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(1);
  tft.setCursor(8, 8);
  tft.print(tft.width());
  tft.print('x');
  tft.print(tft.height());

  delay(1500);
}

void symbolTest() {
  for (byte s = 0; s < SYMBOL_COUNT; s++) {
    Serial.print(F("Symbol "));
    Serial.println(s);
    drawSymbol(s);
    delay(800);
  }
}

/**
 * Dieselben Symbole wie im Automaten - so siehst du hier schon, wie die
 * Walzen spaeter aussehen.
 */
void drawSymbol(byte symbol) {
  const int16_t cx = tft.width() / 2;
  const int16_t cy = tft.height() / 2;

  tft.fillScreen(ST77XX_BLACK);

  switch (symbol) {
    case 0: // Kirschen
      tft.fillCircle(cx - 20, cy + 18, 20, ST77XX_RED);
      tft.fillCircle(cx + 20, cy + 24, 16, ST77XX_RED);
      tft.drawLine(cx - 20, cy + 18, cx + 4, cy - 34, ST77XX_GREEN);
      tft.drawLine(cx + 20, cy + 24, cx + 4, cy - 34, ST77XX_GREEN);
      break;

    case 1: // Zitrone
      tft.fillRoundRect(cx - 34, cy - 20, 68, 40, 20, ST77XX_YELLOW);
      break;

    case 2: // Glocke
      tft.fillCircle(cx, cy - 4, 28, ST77XX_ORANGE);
      tft.fillRect(cx - 28, cy - 4, 56, 26, ST77XX_ORANGE);
      tft.fillRect(cx - 34, cy + 22, 68, 8, ST77XX_ORANGE);
      tft.fillCircle(cx, cy + 36, 6, ST77XX_ORANGE);
      break;

    case 3: // Stern
      tft.fillTriangle(cx, cy - 36, cx - 32, cy + 20, cx + 32, cy + 20, ST77XX_CYAN);
      tft.fillTriangle(cx, cy + 36, cx - 32, cy - 20, cx + 32, cy - 20, ST77XX_CYAN);
      break;

    case 4: // Herz
      tft.fillCircle(cx - 16, cy - 10, 17, ST77XX_MAGENTA);
      tft.fillCircle(cx + 16, cy - 10, 17, ST77XX_MAGENTA);
      tft.fillTriangle(cx - 32, cy - 2, cx + 32, cy - 2, cx, cy + 38, ST77XX_MAGENTA);
      break;

    default: // Sieben
      tft.setTextColor(ST77XX_WHITE);
      tft.setTextSize(8);
      tft.setCursor(cx - 22, cy - 28);
      tft.print('7');
      break;
  }
}
