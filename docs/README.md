# Slot-Automat

Ein kleiner Spielautomat mit einem Arduino Mega 2560. Drei TFT-Displays sind die Walzen, gedreht wird per Knopfdruck. Ein RC522 RFID-Leser ist schon mit verkabelt, wird in den Sketches aber noch nicht benutzt.

## Hardware

- Arduino Mega 2560
- 3x ST7735 Display (1,8", 128x160, SPI)
- RC522 RFID-Leser
- Taster
- grüne und rote LED, je 220 Ohm Vorwiderstand
- Summer
- 3,3V Spannungsregler für Displays und Leser

## Pins

- RC522: SDA 53, SCK 52, MOSI 51, MISO 50, RST 5
- Displays (gemeinsam): SCL 52, SDA 51, DC 40, RES 41
- Display CS: links 42, mitte 43, rechts 44
- Taster 2 (gegen GND), LED grün 6, LED rot 7, Summer 8

Displays und Leser laufen mit 3,3V. Der 3V3 Pin vom Mega liefert dafür zu wenig Strom, deshalb hängen sie an einem eigenen Regler. Die genaue Verkabelung steht in [VERKABELUNG.md](VERKABELUNG.md), den Schaltplan gibt es als Visio-Datei: [Schaltplan (aufgeräumt).vsdx](<Schaltplan (aufgeräumt).vsdx>).

## Sketches

- `arduino/Slot`: Grundgerüst, zeigt L, M und R auf den drei Displays
- `arduino/spin_test`: Knopf drücken, drei Zahlen würfeln, drei gleiche gewinnen
- `arduino/spin_sprites`: wie spin_test, nur mit Symbolen (Sonne, Kirsche, Sieben, Zitrone, Orange, Kleeblatt)
- `arduino/display_test`: testet ein einzelnes Display
- `arduino/spin_rfid`: Lesen der RFID Karten Values

## Bibliotheken

Über den Bibliotheksverwalter der Arduino IDE installieren:

- MFRC522
- Adafruit ST7735 and ST7789 Library
- Adafruit GFX Library
