# Stockholm Radio

## Projektstand vom 30. Dezember 2026

Die [Power-PCB](powerpcb/) ist bestückt. Die [Logic-PCB](logicpcb/) liegt als KiCad-Entwurf vor und ist noch nicht bestückt. Für die Inbetriebnahme übernimmt ein per USB versorgter ESP32 die Steuerung über J5.

**Offener Audiobefund:** Im Bluetooth-Betrieb des JAB5 genügte der 12,288-MHz-Takt des Raspberry Pi, um das leise Störgeräusch zu reproduzieren. Die Ursache des fehlenden Tons im I²S-Betrieb ist noch offen.

- [Messprotokoll, MCLK-Vergleich und nächste Prüfungen](docs/inbetriebnahme.md)
- [ESP32-Testfirmware für die Power-PCB](esp32_power_test/) · [Bauteilreferenzen](Bauteilreferenzen.xlsx)
- [Ursprünglicher Entwurf der Logic-PCB](logicpcb/PLAN.md)

Das PlatformIO-Projekt im Hauptverzeichnis testet das Display. Die folgenden Abschnitte beschreiben diese ältere Testkonfiguration.

# ESP32 E-Ink Testfirmware

Minimales PlatformIO-Projekt fuer VS Code. Die Firmware initialisiert ein SPI-E-Ink-Display mit GxEPD2 und haelt die Kalibrierbilder als eigenes Modul bereit, damit sie nach dem Einbau wieder gezielt verwendet werden koennen.

## Hardware

- Board: ESP32 DevKit (`esp32dev`)
- Framework: Arduino
- Display-Bibliothek: GxEPD2
- Display: Waveshare 7.5inch e-Paper V2, 800x480, black/white, SPI
- GxEPD2-Klasse: `GxEPD2_750_GDEY075T7`

## Pinbelegung

| Display-Pin | ESP32-Pin |
| --- | --- |
| VCC | 3.3V |
| GND | GND |
| DIN / MOSI | GPIO23 |
| CLK / SCK | GPIO18 |
| CS | GPIO5 |
| DC | GPIO17 |
| RST | GPIO16 |
| BUSY | GPIO4 |

GPIO23 und GPIO18 sind die Standard-SPI-Pins des ESP32 fuer MOSI und SCK. Sie muessen im Code nicht separat gesetzt werden, solange die Arduino-SPI-Defaults verwendet werden.

## Bedienelemente

Die Firmware ist für zwei Drehgeber vorbereitet. Ihre Pins stehen in
`include/input_config.h` bewusst auf `PIN_UNASSIGNED`, bis die Verdrahtung
feststeht. Dann werden pro Drehgeber A, B und Tasterpin eingetragen:

- Lautstärke-Drehgeber: Drehung sendet `{"type":"input","event":"volume","delta":1|-1}`; ein zweisekündiges Halten seines Tasters fordert das Herunterfahren an.
- Menü-Drehgeber: Drehung sendet `menu_rotate`; Druck sendet `menu_press`.

Die Rücknavigation passiert über die sichtbaren `< Zurueck`-Einträge der UI;
ein zusätzlicher Zurück-Taster ist nicht vorgesehen.

## Power-Taster

Auch die Pins des Power-Tasters und des Pi-Startimpulses sind bis zur bestätigten
Verdrahtung in `include/input_config.h` deaktiviert. Nach dem Eintragen nutzt
die Firmware den internen Pullup; der Taster wird zwischen dem gewählten GPIO
und GND verdrahtet.

Wenn der Taster ca. 2 Sekunden gehalten wird, sendet der ESP32 ueber Serial/USB:

```json
{"type":"system","command":"shutdown"}
```

Der Raspberry Pi muss diese Zeile auswerten und danach sein Shutdown-Kommando
starten. Der ESP32 wartet kurz und zeigt anschliessend auf dem E-Ink-Display an,
dass der Raspberry Pi aus ist. Danach geht der ESP32 in Light-Sleep-Standby, um
Strom zu sparen. Das E-Ink-Display behaelt die Anzeige ohne weitere Versorgung
durch den Displaycontroller.

Ein weiterer Druck auf denselben Taster weckt den ESP32 wieder. Danach gibt die
Firmware einen Startimpuls auf GPIO21 aus und zeigt auf dem Display an, dass der
Raspberry Pi startet.

Der konfigurierte Start-GPIO muss mit einer geeigneten Start-/Power-Schaltung fuer den Raspberry Pi
verbunden werden, zum Beispiel ueber Transistor, Optokoppler oder ein
Power-Management-Modul. Der ESP32-Pin darf nicht direkt mit 5V-Signalen oder
einem ungeprueften Raspberry-Pi-Power-Pin verbunden werden. Der Startimpuls ist
standardmaessig aktiv-low und dauert 700ms.

## Displaymodell

Das Projekt ist aktuell fuer das Waveshare 7.5inch e-Paper V2 mit der GxEPD2-Klasse `GxEPD2_750_GDEY075T7` vorbereitet:

```cpp
GxEPD2_BW<GxEPD2_750_GDEY075T7, GxEPD2_750_GDEY075T7::HEIGHT> display(
    GxEPD2_750_GDEY075T7(EINK_CS, EINK_DC, EINK_RST, EINK_BUSY));
```

Wenn spaeter ein anderes Display verwendet wird, ersetze `GxEPD2_750_GDEY075T7` durch die passende Klasse aus den GxEPD2-Beispielen.

## Nutzung

1. Ordner `esp32-eink` in VS Code mit PlatformIO oeffnen.
2. ESP32 DevKit anschliessen.
3. Projekt bauen und hochladen.
4. Seriellen Monitor mit `115200` Baud oeffnen.

Beim Start wird kein Display-Testbild automatisch gezeichnet. Die Tests werden ueber den seriellen Monitor gestartet:

| Befehl | Funktion |
| --- | --- |
| `CALIBRATE` | 800x480-Kalibrierraster mit Aussenrahmen, 10-Pixel-Raster, 50-Pixel-Hauptlinien, Fadenkreuz, markierten Y-Prueflinien und sichtbarem Bereich |
| `STRIPES_H` | Horizontale 10-Pixel-Streifen mit Y-Startkoordinaten links und rechts |
| `STRIPES_V` | Vertikale 10-Pixel-Streifen mit X-Startkoordinaten oben und unten |
| `VISIBLE` | Test des konfigurierten sichtbaren Bereichs |
| `TEST` | Einfacher Texttest |

Zusätzlich akzeptiert die Firmware JSONL-Displaynachrichten vom Raspberry Pi:

```json
{"type":"display","screen":"now_playing","title":"Sender","subtitle":"Info","volume":40,"status":"Bereit"}
```

```json
{"type":"display","screen":"menu","title":"Sender","items":["Sender 1"],"selected":0,"volume":40,"status":"Sender waehlen"}
```

Alle Testbilder verwenden `display.setFullWindow()` und den normalen GxEPD2-Seitenrefresh ueber `firstPage()`/`nextPage()`. Es werden keine Bilddateien, keine Canvas-Skalierung und keine automatische Zentrierung oder Beschneidung durch eine Bildbibliothek verwendet.

Beim Start zeigt der ESP32 „Warte auf Raspberry Pi“. Danach übernimmt er
die vom Pi gesendete Jetzt-läuft- oder Menüansicht.

## Sichtbarer Bereich

Die zentralen Konfigurationswerte stehen in `include/display_config.h`:

```cpp
VISIBLE_X = 0
VISIBLE_Y = 40
VISIBLE_WIDTH = 800
VISIBLE_HEIGHT = 420
```

Damit ist der vermutete sichtbare Bereich aktuell `x = 0..799` und `y = 40..459`.

## Rotation und Koordinaten

Die Kalibrierfunktionen verwenden `display.setRotation(2)` und damit die native 800x480-Koordinatenflaeche der Klasse `GxEPD2_750_GDEY075T7` um 180 Grad gedreht. Diese Rotation entspricht dem aktuellen Projektstand in `include/display_config.h`.

Bei der aktuellen Rotation gilt im Code:

- `x = 0` bis `x = 799` verlaeuft entlang der langen Displayseite.
- `y = 0` ist die physische lange Kante, an der im Kalibrierbild die Labels `y=0`, `y=20` und `y=30` erscheinen.
- `y = 479` ist entsprechend die gegenueberliegende lange Kante.

Falls das Panel mechanisch gedreht eingebaut ist, kann die physische Zuordnung am sichersten direkt am `CALIBRATE`-Bild abgelesen werden: Die Kante mit den Labels `y=0`, `y=20`, `y=30` ist die physische `y=0`-Seite dieser Firmware.

## PlatformIO-Befehle

```sh
pio run
pio run --target upload
pio device monitor -b 115200
```

Im seriellen Monitor danach einen Testbefehl senden, zum Beispiel:

```text
CALIBRATE
```

Der VS-Code-Serial-Monitor darf dabei `Line ending: None` verwenden; die Firmware erkennt bekannte Befehle auch ohne abschliessendes Newline. Mit `CR`, `LF` oder `CRLF` funktioniert es ebenfalls.

## Projektstruktur

- `include/display_config.h`: Display-Pins, native Groesse, Rotation und sichtbarer Bereich.
- `include/calibration.h`: Oeffentliche Kalibrierfunktionen zum spaeteren Wiedereinbinden.
- `src/calibration.cpp`: Alle Kalibrierbilder und Zeichenhelfer.
- `include/display_menu.h` und `src/display_menu.cpp`: JSONL-Menueansichten fuer Raspberry-Pi-Display-State.
- `src/main.cpp`: Displayobjekt, serieller Befehlsdispatcher und einfacher Texttest.

Die Raspberry-Pi-Grundstruktur liegt eine Ebene hoeher unter `/home/theop/radio`.

---

# Standalone-Hardwaretests fuer Taster und Drehgeber

Die beiden Unterordner `esp32_buttons` und `esp32_controls` sind eigenstaendige
PlatformIO-Projekte. Sie veraendern oder verwenden die oben beschriebene
E-Ink-Firmware nicht. Beide Tests arbeiten mit dem Arduino-Framework, geben nur
Zustandsaenderungen aus und benoetigen keine zusaetzlichen Bibliotheken.

## Zuordnung und Boarddefinitionen

| Projekt | Hardware | PlatformIO-Board | Framework |
| --- | --- | --- | --- |
| `esp32_buttons` | Klassischer ESP32-WROOM-32, 38 Pins | `esp32dev` | Arduino-ESP32 3.3.7 |
| `esp32_controls` | ESP32-C6-DevKitC-1 mit ESP32-C6-WROOM-1 und zwei USB-C-Buchsen | `esp32-c6-devkitc-1` | Arduino-ESP32 3.3.7 |

Fuer beide Testprojekte ist die Arduino-faehige pioarduino-Plattform
reproduzierbar auf Version `55.03.37` festgelegt. Damit verwenden sie gemeinsam
Arduino-ESP32 3.3.7, ohne global gleich benannte Framework-Pakete gegeneinander
auszutauschen. Die regulaere PlatformIO-Plattform
`espressif32` bietet die Boarddefinition `esp32-c6-devkitc-1` derzeit nur fuer
ESP-IDF an. Beim ersten C6-Build werden deshalb die gepinnte Plattform und ihre
RISC-V-Toolchain heruntergeladen; dafuer muss `git` installiert sein.

## Verdrahtung ESP32 1: zehn Taster

| Taster | GPIO |
| --- | --- |
| 1 | GPIO13 |
| 2 | GPIO12 |
| 3 | GPIO14 |
| 4 | GPIO27 |
| 5 | GPIO26 |
| 6 | GPIO25 |
| 7 | GPIO18 |
| 8 | GPIO33 |
| 9 | GPIO32 |
| 10 | GPIO19 |

Jeder Taster liegt direkt zwischen seinem GPIO und GND. Alle Eingange laufen als
`INPUT_PULLUP`: offen beziehungsweise nicht gedrueckt ist `HIGH`, gedrueckt ist
`LOW`. Die Firmware entprellt alle zehn Taster unabhaengig fuer 30 ms und meldet
Druecken sowie Loslassen jeweils genau einmal.

## Verdrahtung ESP32 2: zwei ALPS STEC11B01

| Funktion | A | B | Drucktaster | C / Taster-GND |
| --- | --- | --- | --- | --- |
| Drehgeber 1, Lautstaerke | GPIO4 | GPIO5 | GPIO6 | GND |
| Drehgeber 2, Menue | GPIO7 | GPIO8 | GPIO9 | GND |

Auch A, B und Drucktaster werden als `INPUT_PULLUP` betrieben. Die Firmware
wertet jeden gueltigen Quadraturuebergang beider Kanaele aus, verwirft
Zweibit-Spruenge und kompensiert Kontaktprellen durch den
Uebergangsakkumulator. Die Drucktaster werden separat fuer 30 ms entprellt.

Der STEC11B01 besitzt 15 Impulse und 30 fuehlbare Rastungen pro Umdrehung. Daher
ist in `esp32_controls/src/main.cpp` standardmaessig

```cpp
constexpr QuadratureStepMode ENCODER_STEP_MODE = QuadratureStepMode::HALF_STEP;
```

eingestellt: Zwei gueltige Quadraturuebergaenge erzeugen eine Meldung, also eine
Meldung pro Rastung. Fuer eine Meldung pro komplettem Impuls beziehungsweise pro
zwei Rastungen kann die Konstante auf `QuadratureStepMode::FULL_STEP` gesetzt
werden.

Die gemeldete Drehrichtung kann fuer beide Geber getrennt invertiert werden:

```cpp
constexpr bool VOLUME_DIRECTION_INVERTED = false;
constexpr bool MENU_DIRECTION_INVERTED = false;
```

Wenn die mechanisch als rechts empfundene Richtung als `links` erscheint, nur
die passende Konstante auf `true` setzen; die Pinbelegung bleibt unveraendert.

## ESP32-C6: GPIO 8, Strap-Pins und USB-Buchsen

Beim Espressif ESP32-C6-DevKitC-1 treibt GPIO8 zusaetzlich den Dateneingang der
integrierten adressierbaren RGB-LED. Dieser LED-Eingang ist hochohmig, sodass
GPIO8 weiterhin als `INPUT_PULLUP` fuer Kanal B nutzbar ist. Die Testfirmware
steuert die RGB-LED nicht; bei Drehbewegungen kann ihr Zustand trotzdem
undefiniert wirken. Die vorgegebene Verdrahtung bleibt unveraendert.

GPIO8 und GPIO9 sind ausserdem Strap-Pins. Nach dem Reset stehen sie als normale
GPIOs zur Verfuegung. Wird der Menue-Drucktaster an GPIO9 waehrend Einschalten
oder Reset gehalten, kann der C6 jedoch abhaengig vom gleichzeitigen Pegel an
GPIO8 in den Download-Bootmodus starten. Fuer den Hardwaretest deshalb den
Menue-Taster beim Reset nicht gedrueckt halten. Falls diese Boot-Besonderheit in
der spaeteren Anwendung nicht akzeptabel ist, sind GPIO10 als Ersatz fuer GPIO8
und GPIO11 als Ersatz fuer GPIO9 konkret freie Header-Pins dieses Projekts. Sie
wurden bewusst nicht automatisch verwendet; eine Umverdrahtung erfordert vorher
eine Bestaetigung.

GPIO4 und GPIO5 sind ebenfalls Strap-Pins; ihre Pegel waehlen beim Reset
SDIO-Abtastflanken. Da dieser reine Eingabetest kein SDIO verwendet, entsteht
daraus hier kein funktionaler Konflikt. Nach der Strap-Abtastung arbeiten auch
diese Pins normal als Drehgebereingaenge.

Das C6-DevKitC-1 besitzt:

- `USB Type-C to UART`: Onboard-USB-UART-Bruecke; fuer diese Firmware der
  Anschluss erscheint typischerweise als `/dev/ttyUSB*`.
- `ESP32-C6 USB Type-C`: native USB-Serial/JTAG-Buchse; kann ebenfalls zum
  Flashen/JTAG dienen und erscheint typischerweise als `/dev/ttyACM*`.

Die C6-Testfirmware aktiviert USB-CDC beim Boot und spiegelt alle Meldungen mit
115200 Baud sowohl auf die native USB-Buchse (`Serial`) als auch auf die
USB-UART-Buchse (`Serial0`). Damit koennen Flashen und Hardwaretest ueber beide
Buchsen erfolgen.

Beim Start sendet die Firmware zusaetzlich einen schwarzen Datenrahmen an die
adressierbare RGB-LED und gibt GPIO8 danach wieder als Drehgebereingang frei.
Damit bleibt die RGB-LED waehrend des Hardwaretests aus. Fest verdrahtete
Power-LEDs und Aktivitaets-LEDs eines USB-UART-Bausteins liegen nicht an einem
steuerbaren ESP32-GPIO und koennen deshalb nicht per Firmware abgeschaltet
werden.

## Build, Flash und serieller Monitor

Alle Befehle werden aus dem Ordner `esp32-eink` ausgefuehrt. Falls `pio` nicht im
`PATH` liegt, ist in der aktuellen Installation stattdessen
`$HOME/.platformio/penv/bin/pio` zu verwenden.

Build:

```sh
pio run -d esp32_buttons
pio run -d esp32_controls
```

Flashen mit automatischer Porterkennung:

```sh
pio run -d esp32_buttons --target upload
pio run -d esp32_controls --target upload
```

Sind mehrere Boards angeschlossen, zuerst mit `pio device list` die Ports
ermitteln und eindeutig angeben, zum Beispiel:

```sh
pio run -d esp32_buttons --target upload --upload-port /dev/ttyUSB0
pio run -d esp32_controls --target upload --upload-port /dev/ttyACM0
```

Serielle Monitore mit der in beiden Projekten festgelegten Baudrate 115200:

```sh
pio device monitor -d esp32_buttons
pio device monitor -d esp32_controls
```

Bei mehreren angeschlossenen Boards den Port explizit waehlen:

```sh
pio device monitor -d esp32_buttons --port /dev/ttyUSB0 --baud 115200
pio device monitor -d esp32_controls --port /dev/ttyACM0 --baud 115200
```

## Verifizierte Builds

Beide Projekte wurden am 2. August 2026 mit PlatformIO Core 6.1.19 erfolgreich
gebaut:

| Projekt | Plattform | Ergebnis | RAM | Flash |
| --- | --- | --- | --- | --- | --- |
| `esp32_buttons` | pioarduino Espressif32 55.3.37, Arduino-ESP32 3.3.7 | SUCCESS | 22.180 B / 327.680 B (6,8 %) | 291.652 B / 1.310.720 B (22,3 %) |
| `esp32_controls` | pioarduino Espressif32 55.3.37, Arduino-ESP32 3.3.7 | SUCCESS | 14.968 B / 327.680 B (4,6 %) | 283.076 B / 1.310.720 B (21,6 %) |

Die Binaerdateien liegen nach dem Build unter
`esp32_buttons/.pio/build/esp32_buttons/firmware.bin` und
`esp32_controls/.pio/build/esp32_controls/firmware.bin`.
