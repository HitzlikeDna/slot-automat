# Verkabelung

![Signalverdrahtung](schaltplan.svg)

Vier Leitungen gehen vom Mega an **alle** Module gleichzeitig. Dazu bekommt jedes
Modul eine oder mehrere eigene Leitungen — darüber wird entschieden, wer gerade
gemeint ist. Deshalb reichen zehn Pins für vier Module.

## RC522

| Pin am Modul | Mega |
|---|---|
| `SCK` | 52 |
| `MOSI` | 51 |
| `MISO` | 50 |
| `SDA` | 53 |
| `RST` | 5 |

`SDA` ist hier der Chip-Select des Lesers, nicht die Datenleitung.

## Displays

Die oberen vier Leitungen gehen an **alle drei** Displays parallel, nur `CS` ist
je Display eine eigene.

| Pin am Modul | Mega |
|---|---|
| `SCL` | 52 |
| `SDA` | 51 |
| `A0` / `DC` | 40 |
| `RST` / `RES` | 41 |
| `CS` links | 42 |
| `CS` mitte | 43 |
| `CS` rechts | 44 |

Je nach Hersteller steht auf der Platine `SCL` oder `SCK`, `A0` oder `DC`,
`RST` oder `RES` — das ist jeweils dasselbe.

**Die Displays sprechen SPI, nicht I²C.** Dass die Pins `SCL` und `SDA` heißen,
ist eine Eigenart dieser Module. Sie gehören auf 52 und 51, **nicht** auf die
I²C-Pins 20 und 21 des Mega.

Für 52, 51, 40 und 41 brauchst du je drei Abgänge: einen Draht vom Mega in eine
freie Steckbrettreihe, von dort weiter an die drei Displays.

## Bedienteile

| Bauteil | Mega | Anmerkung |
|---|---|---|
| Spin-Knopf | 2 | gegen GND, interner Pull-up im Sketch |
| LED grün | 6 | + 220 Ω gegen GND |
| LED rot | 7 | + 220 Ω gegen GND |
| Summer | 8 | gegen GND |

## Versorgung

`VCC`, `GND` und `BLK` aller Module liegen an der gemeinsamen 3,3-V-Versorgung.
`BLK` ist die Hintergrundbeleuchtung — fehlt sie, bleibt der Bildschirm dunkel,
obwohl sonst alles richtig sitzt.

Die Module vertragen nur 3,3 V. **Der 3V3-Pin des Mega reicht dafür nicht**: er
liefert etwa 50 mA, drei Displays und der Leser brauchen zusammen rund 250 mA.
Die Versorgung kommt deshalb aus einem eigenen Regler.

Zwei Dinge dazu, die in der Praxis Ärger machen:

**Die Masse muss durchgehend gemeinsam sein** — Regler, Mega, Displays und Leser
hängen an derselben GND-Schiene. Getrennte Massen sind die häufigste Ursache für
Displays, die scheinbar grundlos flackern.

**Zwei Regler gehören nicht mit ihren Ausgängen zusammengeschaltet.** Sie teilen
sich den Strom nicht gleichmäßig: der mit der minimal höheren Ausgangsspannung
übernimmt fast alles und wird heiß. Wenn zwei Regler im Spiel sind, bekommt jeder
seine eigene Schiene mit fest zugeteilten Verbrauchern — gemeinsam ist nur GND.

## Pegel

Die ST7735-Module mit acht Pins (`GND VCC SCL SDA RES DC CS BLK`) haben keinen
Pegelwandler an Bord und erwarten 3,3-V-Logik. Der Mega gibt 5 V aus.

In der Praxis funktioniert der direkte Anschluss meistens und hält lange, ist
aber außerhalb der Spezifikation. Wer es nach Vorschrift will, setzt je
Signalleitung einen Spannungsteiler aus 1 kΩ und 2 kΩ dazwischen oder nimmt
einen `74HC4050` für alle Leitungen auf einmal.

`MISO` braucht keinen Teiler — die Leitung führt ohnehin nur 3,3 V, weil sie vom
Leser zum Mega geht und nicht umgekehrt.
