# Slot-Automat

Ein Arduino Mega 2560 treibt den Automaten: ein RC522 liest die Spielerkarte,
drei ST7735-Displays sind die Walzen, ein Knopf löst den Dreh aus, LEDs und
Summer geben Rückmeldung. Alles läuft auf dem Mega selbst.

```
 [RC522] --SPI--> [Mega 2560] --SPI--> [3x ST7735]
                       ^
                  [Knopf] [LEDs] [Summer]
```

## Verzeichnisse

| Ordner                  | Inhalt                                                  |
|-------------------------|---------------------------------------------------------|
| `arduino/Slot/`         | Hauptsketch. Pinbelegung und die drei Displays          |
| `arduino/spin_test/`    | Dreh per Knopfdruck, zeigt Gewinn oder Niete            |
| `arduino/display_test/` | Test für ein einzelnes Display, ohne Spiellogik         |
| `docs/`                 | Verkabelung und Schaltplan                              |

## Verkabelung

Die vollständige Signalverdrahtung samt Zeichnung, Versorgung und Pegelfrage
steht in [VERKABELUNG.md](VERKABELUNG.md). Kurz gefasst:

| RC522 | Mega 2560 |
|-------|-----------|
| SDA   | 53        |
| SCK   | 52        |
| MOSI  | 51        |
| MISO  | 50        |
| RST   | 5         |
| IRQ   | frei      |

**Der RC522 läuft mit 3,3 V — nicht an 5 V anschließen.**

Die drei Displays teilen sich `SCL` auf 52, `SDA` auf 51, `DC` auf 40 und `RES`
auf 41. Eigen ist je Display nur das `CS`: links 42, mitte 43, rechts 44.

| Bauteil                       | Pin |
|-------------------------------|-----|
| Spin-Knopf (gegen GND)        | 2   |
| grüne LED (+ 220 Ω gegen GND) | 6   |
| rote LED (+ 220 Ω gegen GND)  | 7   |
| Summer                        | 8   |

Der Knopf braucht keinen Widerstand, der Sketch schaltet den internen Pull-up
ein. `A0` bleibt unbeschaltet — das Rauschen am offenen Eingang startet den
Zufallsgenerator.

Die Module vertragen nur 3,3 V und brauchen eine eigene Versorgung: der
3V3-Pin des Mega liefert etwa 50 mA, drei Displays und der Leser zusammen rund
250 mA.

## Sketch aufspielen

In der Arduino IDE den Ordner öffnen, Board „Arduino Mega or Mega 2560", Port
wählen, Upload. Oder per CLI:

```bash
arduino-cli compile --fqbn arduino:avr:mega:cpu=atmega2560 -u -p COM4 arduino/spin_test
```

Benötigte Bibliotheken:

- **MFRC522** von GithubCommunity
- **Adafruit ST7735 and ST7789 Library**
- **Adafruit GFX Library**

Sie müssen im aktiven Sketchbook liegen (`C:\Users\<du>\Documents\Arduino\libraries`),
sonst findet die IDE `MFRC522.h` nicht.

## Wenn etwas nicht geht

**`READY:0x00` oder `READY:0xFF` beim Start** — der RC522 antwortet nicht. Fast
immer die Verkabelung: SPI-Pins vertauscht oder der Leser hängt an 5 V statt
3,3 V.

**Karten werden nicht erkannt, `READY` sieht aber gut aus** — Abstand zu groß
oder die Karte arbeitet auf 125 kHz. Der RC522 liest nur 13,56 MHz
(MIFARE, NTAG).

**Das Display bleibt schwarz** — `BLK` ist die Hintergrundbeleuchtung. Fehlt
sie, bleibt der Bildschirm dunkel, obwohl sonst alles richtig sitzt.

**Rot und Blau sind vertauscht** — die Tab-Variante passt nicht. Im Sketch
`INITR_BLACKTAB` gegen `INITR_GREENTAB` oder `INITR_REDTAB` tauschen. Sieht
alles negativ aus, hilft `invertDisplay(true)`.

**Nur ein Display zeigt etwas** — die `RES`-Leitung hängt an allen drei
gemeinsam. Deshalb bekommt keines der Display-Objekte im Sketch den Reset-Pin
übergeben, sondern wird einmal von Hand zurückgesetzt. Mit Reset-Pin im
Konstruktor löscht jede weitere Initialisierung die bereits fertigen Nachbarn.

**„Zugriff verweigert" beim Upload** — der Serial Monitor hält den COM-Port.
Fenster schließen, dann erneut flashen.

**Die Displays flackern** — meist getrennte Massen. Regler, Mega, Displays und
Leser müssen an derselben GND-Schiene hängen.
