# Stockholm Radio – Logic-PCB V1.0

> Historischer Entwurf vor dem Layout. Siehe [aktuellen Prüfstand](../docs/inbetriebnahme.md).

Ich habe die Logikplatine auf Grundlage deiner tatsächlich vorhandenen Powerplatine, der bisherigen Hardwareentscheidungen und der Firmware geplant. Dabei habe ich die Datenblätter der Bauteile sowie die lokal installierten KiCad-10-Bibliotheken überprüft.

**Die bestehende Powerplatine kann mit ihrer aktuellen Schnittstelle weiterverwendet werden.**

| Eigenschaft | Planung |
|---|---|
| Mikrocontroller | ESP32-S3-WROOM-2-N32R16V |
| Flash / PSRAM | 32 MB / 16 MB |
| Versorgung | 3,3 V über die Power-PCB |
| Platinenabmessungen | 100 × 75 mm, vorläufig |
| Lagen | 4 |
| Bestückung | Einseitig, von Hand lötbar |
| Bestückte Bauteile | 113 |
| Unterschiedliche Artikel | 36 |
| Steckverbinder | 8 |
| Testpunkte | 16 |
| Befestigung | 4 × M3 |

> Planungsstand aus dem Entwurf „Logicplatine planen“. Die Prüfergebnisse beziehen sich auf den damaligen Projektstand. Die Fertigungsfreigabe steht aus.

---

# 1. Gesamtarchitektur

```mermaid
flowchart TD
    POWER["Power-PCB"]
    ESP["ESP32-S3"]
    GPIO["TCA9555"]
    BUTTON["10 Fronttaster"]
    ENC["2 Drehgeber"]
    EINK["7,5 Zoll E-Ink"]
    USB["USB-C"]
    PI["Raspberry Pi 5"]
    CTRL["Ein- und Ausschaltlogik"]
    AMP["Wondom JAB5"]

    POWER -->|"3,3 V dauerhaft"| ESP
    ESP <-->|"I²C und Monitoring"| POWER
    ESP -->|"LED-PWM"| POWER
    ESP <-->|"I²C"| GPIO
    BUTTON --> GPIO
    BUTTON -->|"Taster 1 Wake"| ESP
    ENC --> ESP
    ESP -->|"SPI"| EINK
    ESP <--> USB
    USB <--> PI
    ESP --> CTRL
    PI -->|"Shutdown abgeschlossen"| CTRL
    CTRL -->|"PI_POWER_OFF"| POWER
    CTRL -->|"Power-Taster"| PI
    POWER -->|"5,1 V"| PI
    POWER -->|"24 V"| AMP
    PI -->|"I²S"| AMP
```

Die bisherigen grundlegenden Entscheidungen bleiben erhalten.

- Ein ESP32-S3 übernimmt sämtliche Hardwareeingaben.
- Die zehn Taster werden über einen I²C-Portexpander eingelesen.
- Beide Drehgeber werden direkt am ESP angeschlossen.
- Taster 1 und der Lautstärkedrehgeber können das Radio einschalten.
- Das Display bleibt über seinen vorhandenen Waveshare-Adapter angeschlossen.
- Die Kommunikation mit dem Raspberry Pi erfolgt über USB-C.
- Der ESP bleibt auch bei ausgeschaltetem Raspberry Pi versorgt.
- Audio und I²S verbleiben beim Raspberry Pi und JAB5.

---

# 2. Prüfung der bestehenden Power-PCB

Ich habe den aktuellen Schaltplan und das PCB direkt aus `powerpcb` ausgelesen und mit KiCad 10 geprüft.

| Prüfung | Ergebnis |
|---|---|
| ERC-Fehler | 0 |
| DRC-Fehler | 0 |
| Unverbundene Pads | 0 |
| Abweichungen zwischen PCB und Schaltplan | 0 |
| ERC-Warnungen | 1 |
| DRC-Warnungen | 1 |

Die beiden Warnungen betreffen bereits vorhandene Bibliothekseinträge.

- **U5:** Das Symbol `TXU0101DBVR` fehlt in der eingebundenen SamacSys-Bibliothek.
- **PS2:** Der eingebettete Footprint besitzt 1,5-mm-Pads mit 0,9-mm-Bohrungen. Die Bibliothek enthält kleinere Pads und Bohrungen. Die Pinpositionen sind identisch.

Für die Schnittstelle zur Logikplatine ergibt sich daraus aktuell kein Änderungsbedarf.

## Spannungsversorgung

Auf deiner Power-PCB befindet sich bereits der passende Wandler.

| Bauteil | TEC 6-2410UI |
|---|---|
| Eingang | 9–75 V |
| Ausgang | 3,3 V |
| Ausgangsstrom | 1,8 A |
| Maximale kapazitive Last | 2.200 µF |

Die früher diskutierte zusätzliche Spannungswandlung auf der ESP-Platine entfällt.

### Geplantes Strombudget

| Verbraucher | Auslegungsreserve |
|---|---:|
| ESP32-S3 einschließlich Funkbetrieb | 750 mA |
| E-Ink-Display einschließlich Aktualisierung | 250 mA |
| Portexpander und Eingänge | 50 mA |
| USB- und Steuerlogik | 50 mA |
| Monitoring auf der Power-PCB | 50 mA |
| **Gesamt** | **1.150 mA** |
| **Verbleibende Reserve** | **650 mA** |

Das sind konservativ gewählte Planungswerte. Die tatsächlichen Stromspitzen müssen später gemessen werden.

Die geplante Ausgangskapazität beider Platinen liegt zusammen bei ungefähr 625 µF zuzüglich des Displayadapters. Damit besteht ausreichend Abstand zur zulässigen kapazitiven Last.

---

# 3. Vollständige ESP32-Pinbelegung

## U1 – ESP32-S3-WROOM-2-N32R16V

Dieses Modul bleibt meine Empfehlung für dein Radio.

Es besitzt bereits die Antenne, den Quarz, Flash und PSRAM. Besonders wichtig für deinen Aufbau ist, dass Espressif das Verlöten des mittleren Massepads ausdrücklich als optional beschreibt. Die äußeren Kontakte lassen sich mit einem normalen Lötkolben verlöten.

**KiCad-Symbol und Footprint**

```text
RF_Module:ESP32-S3-WROOM-2
```

Beide sind in deiner installierten KiCad-Version vorhanden.

### Verbindliche Belegung für diesen Entwurf

| GPIO | Modul-Pin | Netzname | Funktion |
|---:|---:|---|---|
| 0 | 27 | `ESP_BOOT` | Boot-Taster |
| 1 | 39 | `LED_PWM` | Hintergrundbeleuchtung |
| 2 | 38 | `USB_VBUS_OK` | USB-Verbindung erkennen |
| 4 | 4 | `BTN1_WAKE` | Einschalten über Taster 1 |
| 5 | 5 | `BTN_INT_N` | Interrupt TCA9555 |
| 6 | 6 | `ENC_VOL_A` | Lautstärke A |
| 7 | 7 | `ENC_VOL_B` | Lautstärke B |
| 8 | 12 | `I2C_SDA` | I²C-Daten |
| 9 | 17 | `I2C_SCL` | I²C-Takt |
| 10 | 18 | `EPD_CS` | Display Chip Select |
| 11 | 19 | `EPD_MOSI` | Display Daten |
| 12 | 20 | `EPD_SCK` | Display Takt |
| 13 | 21 | `EPD_DC` | Display Data/Command |
| 14 | 22 | `EPD_RST` | Display Reset |
| 15 | 8 | `ENC_VOL_SW` | Lautstärke drücken |
| 16 | 9 | `ENC_MENU_A` | Menü A |
| 17 | 10 | `ENC_MENU_B` | Menü B |
| 18 | 11 | `ENC_MENU_SW` | Menü drücken |
| 19 | 13 | `USB_D-` | USB-Daten |
| 20 | 14 | `USB_D+` | USB-Daten |
| 21 | 23 | `EPD_BUSY` | Display Status |
| 38 | 31 | `PI_SET` | Pi-Versorgung einschalten |
| 39 | 32 | `MAIN_MON_ALERT` | Gesamtstrom Warnung |
| 40 | 33 | `AMP_MON_ALERT` | Verstärker Warnung |
| 41 | 34 | `PI_MON_ALERT` | Raspberry Pi Warnung |
| 42 | 35 | `PI_KEY` | Pi-Powertaster über Optokoppler |
| 43 | 37 | `UART_TX` | Serviceanschluss |
| 44 | 36 | `UART_RX` | Serviceanschluss |

Bei dieser Belegung bleiben die kritischeren Pins frei.

| GPIO | Begründung |
|---|---|
| GPIO3 | Strapping-Pin |
| GPIO45 | Strapping-Pin |
| GPIO46 | Strapping-Pin |
| GPIO35–37 | Bei diesem Modul nicht extern verfügbar |
| GPIO47–48 | 1,8-V-Spannungsbereich bei dieser Modulvariante |

GPIO39–42 können bei Verwendung der standardmäßigen internen USB-JTAG-Schnittstelle für die vorgesehenen Funktionen genutzt werden.

Ich habe sämtliche zugewiesenen GPIOs programmatisch mit dem installierten KiCad-Symbol abgeglichen. Es gibt keine Doppelbelegung.

---

# 4. Alle Steckverbinder

## Übersicht

| Referenz | Bezeichnung | Anschluss |
|---|---|---|
| J1 | `POWER_PCB_LINK` | Powerplatine |
| J2 | `PI_USB_DATA` | USB-C zum Raspberry Pi |
| J3 | `PI_POWER_CONTROL` | Pi-Powertaster und Abschaltbestätigung |
| J4 | `FRONT_BUTTONS` | 10 Taster |
| J5 | `VOLUME_ENCODER` | Lautstärkedrehgeber |
| J6 | `MENU_ENCODER` | Menüdrehgeber |
| J7 | `EPD_DISPLAY` | Waveshare-Displayadapter |
| J8 | `UART_SERVICE` | Programmierung und Fehlersuche |

Für die internen Kabel verwende ich vorzugsweise **JST-XH mit 2,50 mm Rastermaß**. Diese Steckverbinder sind mechanisch geführt, erhältlich und als THT-Ausführung gut von Hand lötbar.

## J1 – Verbindung zur Powerplatine

Hier übernehmen wir exakt die vorhandene Belegung von J5 auf der Power-PCB.

**Bauteil:** Samtec `TST-106-01-G-D`

**Footprint:**

```text
Connector_IDC:IDC-Header_2x06_P2.54mm_Vertical
```

| Pin | Netz | Richtung aus Sicht der Logic-PCB |
|---:|---|---|
| 1 | `3V3_AON` | Versorgung |
| 2 | `3V3_AON` | Versorgung |
| 3 | `GND` | Masse |
| 4 | `GND` | Masse |
| 5 | `I2C_SDA` | Bidirektional |
| 6 | `I2C_SCL` | Bidirektional |
| 7 | `LED_PWM` | Ausgang |
| 8 | `PI_POWER_OFF` | Ausgang |
| 9 | `MAIN_MON_ALERT` | Eingang |
| 10 | `AMP_MON_ALERT` | Eingang |
| 11 | `PI_MON_ALERT` | Eingang |
| 12 | NC | Reserve |

Als Verbindungskabel eignet sich das Samtec `IDSD-06-D-06.00-G` mit ungefähr 15 cm Länge. Die Verbindung muss gerade 1:1 ausgeführt werden.

Die Pinbelegung wurde direkt gegen die zwölf Pads deiner bestehenden Power-PCB geprüft.

## J2 – USB-C zum Raspberry Pi

**Bauteil:** GCT `USB4085-GF-A`

**Footprint:**

```text
Connector_USB:USB_C_Receptacle_GCT_USB4085
```

Diese USB-C-Buchse besitzt 16 durchkontaktierte Anschlüsse und unterstützt USB 2.0. Damit eignet sie sich für die Handbestückung.

| Anschluss | Verbindung |
|---|---|
| A6 und B6 | USB D+ |
| A7 und B7 | USB D− |
| A5 | 5,1 kΩ nach GND |
| B5 | 5,1 kΩ nach GND |
| VBUS | USB-Spannungserkennung |
| GND | GND |
| Shield | GND |
| SBU1 / SBU2 | NC |

**Die 5 V des USB-Kabels dürfen die ESP-Platine nicht versorgen.**

Dafür plane ich zusätzlich eine automatische Trennung der Datenleitungen ein, die ich in Abschnitt 7 beschreibe.

## J3 – Raspberry-Pi-Power-Control

**Bauteil:** `B4B-XH-A`

| Pin | Netz | Raspberry Pi 5 |
|---:|---|---|
| 1 | `PI_J2_SIGNAL` | Powertaster-Signal |
| 2 | `PI_J2_GND` | Masse des Powertasters |
| 3 | `PI_SHUTDOWN_OK` | GPIO26, physischer Pin 37 |
| 4 | `PI_GND` | Physischer Pin 39 |

Der Raspberry Pi 5 besitzt mit J2 einen vorgesehenen Anschluss für einen externen Powertaster. Die Polarität der beiden Kontakte wird vor dem Anschluss des Optokopplers am tatsächlichen Pi geprüft.

GPIO26 ist eine neue Planungsentscheidung. Er kollidiert mit keiner der bisher vorgesehenen I²S-Leitungen.

## J4 – Zehn Fronttaster

**Bauteil:** `B12B-XH-A`

| Pin | Netz | TCA9555 |
|---:|---|---|
| 1 | GND | – |
| 2 | `BTN_01` | P00 |
| 3 | `BTN_02` | P01 |
| 4 | `BTN_03` | P02 |
| 5 | `BTN_04` | P03 |
| 6 | `BTN_05` | P04 |
| 7 | `BTN_06` | P05 |
| 8 | `BTN_07` | P06 |
| 9 | `BTN_08` | P07 |
| 10 | `BTN_09` | P10 |
| 11 | `BTN_10` | P11 |
| 12 | GND | – |

Alle Taster werden als normalerweise offene Schließer gegen GND angeschlossen.

Taster 1 wird zusätzlich über einen Widerstand mit GPIO4 verbunden. Dadurch kann der ESP auch unabhängig von einer laufenden I²C-Abfrage aufgeweckt werden.

Eine separate Tasterplatine ist bei dieser Lösung optional.

## J5 und J6 – Drehgeber

Jeweils **JST `B5B-XH-A`**.

| Pin | Funktion | J5 Lautstärke | J6 Menü |
|---:|---|---|---|
| 1 | Kanal A | GPIO6 | GPIO16 |
| 2 | Common | GND | GND |
| 3 | Kanal B | GPIO7 | GPIO17 |
| 4 | Drucktaster | GPIO15 | GPIO18 |
| 5 | Drucktaster Masse | GND | GND |

Damit können deine vorhandenen ALPS-Drehgeber weiterhin verwendet werden.

## J7 – E-Ink-Display

**Bauteil:** `B9B-XH-A`

| Pin | Displayanschluss | Verbindung |
|---:|---|---|
| 1 | VCC | `3V3_AON` |
| 2 | GND | GND |
| 3 | DIN | GPIO11 |
| 4 | CLK | GPIO12 |
| 5 | CS | GPIO10 |
| 6 | DC | GPIO13 |
| 7 | RST | GPIO14 |
| 8 | BUSY | GPIO21 |
| 9 | PWR | 3,3 V über 0 Ω |

Die Reihenfolge entspricht dem Schaltplan des Waveshare Driver HAT Rev. 2.3. Bei dieser Revision empfiehlt Waveshare, PWR mit 3,3 V zu verbinden. Dafür wird zusätzlich eine alternative, zunächst unbestückte Verbindung zum Portexpander vorgesehen.

Die konkrete Revision deines vorhandenen Adapters muss vor der Kabelkonfektion noch bestätigt werden.

## J8 – Serviceanschluss

Dreipolige Stiftleiste, 2,54 mm.

| Pin | Funktion |
|---:|---|
| 1 | GND |
| 2 | ESP TX / GPIO43 |
| 3 | ESP RX / GPIO44 |

Damit kann der ESP auch bei Problemen mit der nativen USB-Schnittstelle über einen externen 3,3-V-UART-Adapter programmiert werden.

---

# 5. Taster und Drehgeber

## U2 – TCA9555PWR

Der bereits vorgesehene Portexpander bleibt geeignet.

| Eigenschaft | Wert |
|---|---|
| Hersteller | Texas Instruments |
| Versorgung | 3,3 V |
| Eingänge/Ausgänge | 16 |
| Gehäuse | TSSOP-24 |
| Pinabstand | 0,65 mm |
| I²C-Adresse | `0x20` |

Der Baustein besitzt interne schwache Pull-ups und einen Interrupt-Ausgang. Aufgrund der Kabellängen innerhalb des Radios erhalten die Bedienelemente zusätzlich externe Widerstände und Filter.

**KiCad**

```text
Interface_Expansion:TCA9555PWR
Package_SO:TSSOP-24_4.4x7.8mm_P0.65mm
```

### Belegung

| Port | Verwendung |
|---|---|
| P00–P07 | Taster 1–8 |
| P10–P11 | Taster 9–10 |
| P12 | Rückmeldung der Pi-Versorgungsfreigabe |
| P13 | Optionale Display-Power-Steuerung |
| P14–P17 | Reserve |

A0, A1 und A2 werden auf GND gelegt.

### Eingangsbeschaltung

Alle zehn Taster und die sechs Drehgebersignale erhalten jeweils die gleiche Grundbeschaltung.

- 470 Ω Serienwiderstand
- 4,7 kΩ Pull-up nach `3V3_AON`
- 10 nF nach GND
- ESD-Schutz am Steckverbinder

Der geschlossene Kontakt erzeugt rechnerisch ungefähr 0,3 V am Eingang. Die RC-Zeitkonstante beträgt beim Öffnen etwa 47 µs. Die eigentliche Tasterentprellung bleibt in der Firmware.

Damit benötigen wir für alle Bedienelemente zusammen 16 Serienwiderstände, 16 Pull-ups und 16 Kondensatoren.

---

# 6. I²C und Monitoring

Die vorhandenen INA226 auf der Powerplatine habe ich anhand ihrer tatsächlichen Adressbeschaltung geprüft.

| Bauteil | A1 | A0 | Adresse |
|---|---|---|---|
| TCA9555 | GND | GND | `0x20` |
| INA226 Gesamtstrom | GND | GND | `0x40` |
| INA226 Verstärker | GND | 3,3 V | `0x41` |
| INA226 Raspberry Pi | 3,3 V | GND | `0x44` |

**Es besteht kein Adresskonflikt.** Die INA226-Adressierung entspricht der Tabelle von Texas Instruments.

Auf der Logikplatine werden einmalig zwei Pull-ups eingebaut.

| Bauteil | Wert | Verbindung |
|---|---:|---|
| R3 | 2,2 kΩ | SDA nach `3V3_AON` |
| R4 | 2,2 kΩ | SCL nach `3V3_AON` |

Für den gemeinsamen Bus plane ich zunächst **100 kHz**.

Selbst bei einer angenommenen Buskapazität von 400 pF ergibt sich eine rechnerische Anstiegszeit von 746 ns. Der Grenzwert im Standardmodus beträgt 1.000 ns.

### Bereits berechnete INA226-Konfiguration

Alle drei vorhandenen Shunts besitzen 5 mΩ.

| Parameter | Wert |
|---|---:|
| Shunt | 0,005 Ω |
| Current LSB | 0,5 mA |
| Calibration Register | 2048 |
| Positiver Messbereich | ca. 16,38 A |
| Spannungsabfall bei 5 A | 25 mV |

Diese Werte können später direkt als Grundlage für die Firmware verwendet werden.

---

# 7. USB-C und Schutz gegen Rückspeisung

Hier würde ich die ursprüngliche Planung erweitern.

Da der ESP dauerhaft eingeschaltet bleibt, während der Raspberry Pi vollständig abgeschaltet werden kann, sollten auch die USB-Datenleitungen automatisch getrennt werden.

| Bauteil | Funktion |
|---|---|
| U3 – TPS3808G01DBVR | Erkennt vorhandene USB-Spannung |
| U4 – FSUSB42MUX | Schaltet USB-Datenleitungen |
| D1 – USBLC6-2SC6 | ESD-Schutz |
| R8, R9 | USB-C-CC-Widerstände |
| R10, R11 | USB-Serienwiderstände |

```mermaid
flowchart LR
    PI["Raspberry Pi"] --> J2["USB-C"]
    J2 --> D1["ESD-Schutz"]
    D1 --> U4["USB-Schalter"]
    U4 --> ESP["ESP32-S3"]
    J2 -->|"VBUS"| U3["Spannungsüberwachung"]
    U3 -->|"Freigabe"| U4
    U3 -->|"GPIO2"| ESP
```

Für den TPS3808G01 habe ich einen Spannungsteiler aus 10,1 kΩ und 1 kΩ mit jeweils 0,1 % Toleranz berechnet.

| Zustand | Verhalten |
|---|---|
| USB-Spannung vorhanden | Datenverbindung freigegeben |
| USB-Spannung fehlt | Datenleitungen getrennt |
| ESP läuft im Standby | Keine aktive USB-Verbindung zum ausgeschalteten Pi |

Die nominelle Schaltschwelle liegt bei 4,496 V. Unter Berücksichtigung der Widerstands- und Schwellwerttoleranzen liegt die berechnete Einschaltschwelle unter 4,75 V.

Espressif verlangt bei eigenversorgten USB-Geräten eine VBUS-Erkennung. Der FSUSB42 eignet sich als USB-2.0-Datenschalter.

### Verdrahtung des USB-Schalters

| U4-Pin | Verbindung |
|---:|---|
| 1 | `3V3_AON` |
| 2 | `USB_VBUS_OK` |
| 3 | D+ vom ESD-Schutz |
| 4 | D− vom ESD-Schutz |
| 5 | GND |
| 6, 7 | NC |
| 8 | Über 22 Ω an GPIO19 |
| 9 | Über 22 Ω an GPIO20 |
| 10 | GND |

Die 22-Ω-Widerstände werden möglichst nahe am ESP platziert.

---

# 8. Ein- und Ausschaltsteuerung des Raspberry Pi

Das ist die wichtigste Erweiterung gegenüber dem bisherigen Konzept.

Auf deiner Powerplatine ist folgende Schaltung bereits vorhanden.

- PS1 – TEN 30-2411
- Q2 – 2N7002
- R8 – 1 kΩ
- R9 – 100 kΩ

Für den vorhandenen Wandler gilt:

| `PI_POWER_OFF` | Wandler | Raspberry Pi |
|---|---|---|
| LOW | Eingeschaltet | Versorgt |
| HIGH | Ausgeschaltet | Stromlos |
| Offen | Eingeschaltet | Versorgt |

Das gilt auch für die früher betrachtete WIN-Variante.

Ein einfacher ESP-Ausgang hätte dadurch einen Nachteil. Bei einem Neustart des ESP könnte der zuvor abgeschaltete Raspberry Pi unbeabsichtigt wieder starten.

Deshalb plane ich einen separaten Schaltungsteil zur Speicherung des Schaltzustandes.

## Zusätzliche Bauteile

| Referenz | Bauteil | Aufgabe |
|---|---|---|
| U5 | SN74HCS74DR | Speichert den Einschaltzustand |
| U6 | TPS3808G30DBVR | Definierter Einschaltreset |
| OK1 | SFH6156-3 | Betätigt den Pi-Powertaster |
| OK2 | SFH6156-3 | Empfängt die Abschaltbestätigung |

Der SN74HCS74 besitzt Schmitt-Trigger-Eingänge sowie separate Setz- und Rücksetzeingänge. Er ist im gut handlötbaren SOIC-14-Gehäuse erhältlich.

## Funktionsablauf

```mermaid
stateDiagram-v2
    [*] --> Standby
    Standby --> Einschalten: Taster 1 oder Lautstärkedruck
    Einschalten --> Start: Versorgung freigeben
    Start --> Betrieb: Pi meldet Bereitschaft
    Betrieb --> Herunterfahren: Ein/Aus lange drücken
    Herunterfahren --> Abschalten: Linux gibt GPIO26 frei
    Abschalten --> Standby: 5,1 V trennen
    Herunterfahren --> Fehler: Keine Bestätigung
    Fehler --> Betrieb: Versorgung bleibt aktiv
```

### Einschalten

1. Der ESP erkennt Taster 1 oder den Druck des Lautstärkedrehgebers.
2. GPIO38 gibt einen kurzen HIGH-Impuls aus.
3. U5 speichert den Zustand.
4. `PI_POWER_OFF` wird LOW.
5. Der Raspberry Pi erhält seine Versorgung.
6. USB wird automatisch verbunden.
7. Der ESP wartet auf die Bereitschaftsmeldung des Pi.

### Ausschalten

1. Der Ein-/Aus-Taster wird für zwei Sekunden gehalten.
2. Der ESP schaltet die Beleuchtung aus.
3. Der ESP fordert über USB das Herunterfahren an.
4. Linux fährt kontrolliert herunter.
5. GPIO26 signalisiert über OK2, dass die Versorgung getrennt werden darf.
6. U6 setzt U5 zurück.
7. Der Pi-Wandler wird abgeschaltet.
8. Der ESP wechselt in den Standby.

Für diesen Ablauf ist auf dem Raspberry Pi später das Overlay `gpio-poweroff` vorgesehen. Es stellt ein explizites Abschaltsignal für eine externe Stromsteuerung bereit. Seine Auswirkungen auf den normalen Neustart müssen am konkreten Pi-5-System getestet werden.

### Beschaltung von U5

| Pin | Funktion | Verbindung |
|---:|---|---|
| 1 | CLR | `RUN_CLR_N` von U6 |
| 2 | D | `3V3_AON` |
| 3 | CLK | GPIO38 mit 10 kΩ Pulldown |
| 4 | PRE | `3V3_AON` |
| 5 | Q | Rückmeldung an TCA9555 P12 |
| 6 | invertiertes Q | `PI_POWER_OFF` |
| 7 | GND | GND |
| 8, 9 | Unbenutzte Ausgänge | NC |
| 10, 13 | PRE, CLR | `3V3_AON` |
| 11, 12 | CLK, D | GND |
| 14 | VCC | `3V3_AON` |

Die beiden Optokoppler verwenden wir weiterhin, obwohl die Platinen über die gemeinsame Versorgung bereits eine gemeinsame Masse besitzen. Sie entkoppeln die jeweiligen Steuersignale.

**Ein wichtiger Prüfpunkt bleibt bestehen:** Beim erstmaligen Einschalten des 24-V-Netzteils könnten beide Spannungswandler nahezu gleichzeitig anlaufen. Ein kurzer 5-V-Impuls vor dem Aufbau der 3,3-V-Versorgung lässt sich mit der bestehenden Power-PCB rechnerisch nicht ausschließen. Das muss am ersten Aufbau mit dem Oszilloskop geprüft werden.

Außerdem bleibt der JAB5 mit der derzeitigen Power-PCB im Standby an 24 V angeschlossen. Für eine vollständige Abschaltung des Verstärkers wäre eine zusätzliche Steuerungsmöglichkeit erforderlich.

---

# 9. Vollständige Stückliste

## 9.1 Aktive Bauteile

| Referenz | Anzahl | Herstellerbezeichnung | Gehäuse |
|---|---:|---|---|
| U1 | 1 | ESP32-S3-WROOM-2-N32R16V | WROOM-2 |
| U2 | 1 | TCA9555PWR | TSSOP-24 |
| U3 | 1 | TPS3808G01DBVR | SOT-23-6 |
| U4 | 1 | FSUSB42MUX | MSOP-10 |
| U5 | 1 | SN74HCS74DR | SOIC-14 |
| U6 | 1 | TPS3808G30DBVR | SOT-23-6 |
| OK1, OK2 | 2 | SFH6156-3 | SMDIP-4 |
| D1 | 1 | USBLC6-2SC6 | SOT-23-6 |
| D2–D5 | 4 | ESDA5V3SC5 | SOT-23-5 |

## 9.2 Steckverbinder und Taster

| Referenz | Anzahl | Bauteil |
|---|---:|---|
| J1 | 1 | Samtec TST-106-01-G-D |
| J2 | 1 | GCT USB4085-GF-A |
| J3 | 1 | JST B4B-XH-A |
| J4 | 1 | JST B12B-XH-A |
| J5, J6 | 2 | JST B5B-XH-A |
| J7 | 1 | JST B9B-XH-A |
| J8 | 1 | Stiftleiste 1×3, 2,54 mm |
| SW1, SW2 | 2 | Omron B3F-1000 |

SW1 übernimmt RESET, SW2 übernimmt BOOT.

## 9.3 Widerstände

Alle Widerstände werden als **0805, 1 %, 0,125 W** ausgeführt, soweit keine andere Toleranz angegeben ist.

| Referenz | Anzahl | Wert | Verwendung |
|---|---:|---:|---|
| R1, R2 | 2 | 10 kΩ | ESP EN und BOOT |
| R3, R4 | 2 | 2,2 kΩ | I²C-Pull-ups |
| R5 | 1 | 10 kΩ | TCA9555 Interrupt |
| R6 | 1 | 47 Ω | LED-PWM Serie |
| R7 | 1 | 10 kΩ | LED-PWM Pulldown |
| R8, R9 | 2 | 5,1 kΩ | USB-C CC |
| R10, R11 | 2 | 22 Ω | USB-Daten |
| R12 | 1 | 10,1 kΩ, 0,1 % | VBUS-Teiler oben |
| R13 | 1 | 1 kΩ, 0,1 % | VBUS-Teiler unten |
| R14 | 1 | 10 kΩ | USB-Freigabe |
| R15 | 1 | 10 kΩ | Pi-Set Pulldown |
| R16, R17 | 2 | 10 kΩ | Reset und Shutdown |
| R18 | 1 | 1 kΩ | Shutdown-Filter |
| R19 | 1 | 10 kΩ | Pi-GPIO26 Pulldown |
| R20 | 1 | 470 Ω | Optokoppler OK2 |
| R21 | 1 | 330 Ω | Optokoppler OK1 |
| R22 | 1 | 10 kΩ | Pi-Key Pulldown |
| R23 | 1 | 1 kΩ | Zustandsrückmeldung |
| R24 | 1 | 1 kΩ | Button-1-Wake |
| R25, R26 | 2 | 33 Ω | SPI MOSI und SCK |
| R27, R28 | 2 | 10 kΩ | Display CS und RESET |
| R29 | 1 | 0 Ω | Display PWR |
| R30 | 0 | 0 Ω, DNP | Alternative PWR-Steuerung |
| R31–R46 | 16 | 470 Ω | Eingangsfilter |
| R47–R62 | 16 | 4,7 kΩ | Eingangspull-ups |

**Gesamt: 61 bestückte Widerstände.**

## 9.4 Kondensatoren

| Referenz | Anzahl | Wert | Bauform | Verwendung |
|---|---:|---|---|---|
| C1 | 1 | 100 µF / 25 V | THT | Eingangspuffer |
| C2 | 1 | 22 µF / 10 V | 1210 | ESP-Versorgung |
| C3 | 1 | 100 nF | 0805 | ESP-Abblockung |
| C4 | 1 | 1 µF | 0805 | ESP EN |
| C5 | 1 | 100 nF | 0805 | TCA9555 |
| C6 | 1 | 100 nF | 0805 | U3 |
| C7 | 1 | 100 nF | 0805 | U4 |
| C8 | 1 | 100 nF | 0805 | USB VBUS |
| C9 | 1 | 100 nF | 0805 | U5 |
| C10 | 1 | 100 nF | 0805 | U6 |
| C11 | 1 | 1 µF | 0805 | Shutdown-Filter |
| C12 | 1 | 10 µF | 1206 | Display-Puffer |
| C13 | 1 | 100 nF | 0805 | Display-Abblockung |
| C14–C29 | 16 | 10 nF | 0805 | Eingangsfilter |
| C30, C31 | 0 | DNP | 0805 | USB-Abstimmung |

Für die Keramikkondensatoren verwende ich X7R mit mindestens 10 V Spannungsfestigkeit.

Konkrete Bauteilvorschläge für die größeren Kondensatoren:

- C1 – Panasonic `EEU-FR1E101`
- C2 – KEMET `C1210X226K8RACAUTO`

**Gesamt: 29 bestückte Kondensatoren.**

## 9.5 Kabel und mechanisches Zubehör

| Anzahl | Bauteil |
|---:|---|
| 1 | Samtec IDSD-06-D-06.00-G |
| 1 | USB-A-auf-USB-C-Datenkabel |
| 1 | JST XHP-4 |
| 1 | JST XHP-12 |
| 2 | JST XHP-5 |
| 1 | JST XHP-9 |
| 35 | JST SXH-001T-P0.6 Crimpkontakte für die Platinenseite |
| 1 Satz | Anschlussleitungen, beispielsweise AWG26 |
| 4 | M3-Abstandshalter |
| 4 | M3-Schrauben |
| 2 | Vorhandene ALPS-Drehgeber |
| 10 | Vorhandene Fronttaster |

Für die Crimpkontakte würde ich aufgrund möglicher Fehlcrimpungen mindestens 50 Stück einplanen.

Die JST-Gehäuse und Crimpkontakte sind anhand des Herstellerdatenblatts abgeglichen.

---

# 10. KiCad-Footprints

Diese Footprints habe ich direkt in deiner lokalen KiCad-10-Installation überprüft.

| Bauteil | Footprint |
|---|---|
| U1 | `RF_Module:ESP32-S3-WROOM-2` |
| U2 | `Package_SO:TSSOP-24_4.4x7.8mm_P0.65mm` |
| U3, U6, D1 | `Package_TO_SOT_SMD:SOT-23-6_Handsoldering` |
| U4 | `Package_SO:MSOP-10_3x3mm_P0.5mm` |
| U5 | `Package_SO:SOIC-14_3.9x8.7mm_P1.27mm` |
| OK1, OK2 | `Package_DIP:SMDIP-4_W9.53mm` |
| D2–D5 | `Package_TO_SOT_SMD:SOT-23-5_HandSoldering` |
| J1 | `Connector_IDC:IDC-Header_2x06_P2.54mm_Vertical` |
| J2 | `Connector_USB:USB_C_Receptacle_GCT_USB4085` |
| J3–J7 | `Connector_JST:JST_XH_BxB-XH-A` in jeweiliger Polzahl |
| SW1, SW2 | `Button_Switch_THT:SW_PUSH_6mm_H4.3mm` |
| C1 | `Capacitor_THT:CP_Radial_D6.3mm_P2.50mm` |
| H1–H4 | `MountingHole:MountingHole_3.2mm_M3` |
| TP1–TP16 | `TestPoint:TestPoint_Pad_D1.5mm` |

Für die passiven SMD-Bauteile werden wieder die `HandSolder`-Varianten verwendet.

Bei U5 können wir das pinidentische KiCad-Symbol `74xx:74HC74` mit dem tatsächlichen Bauteilwert `SN74HCS74DR` verwenden. Für die Optokoppler würde ich aus dem pinidentischen Symbol `Isolator:LTV-817S` ein projektspezifisches SFH6156-Symbol ableiten.

Das anspruchsvollste Bauteil für die Handbestückung ist U4 mit 0,5 mm Pinabstand. Das entspricht dem Pinabstand deiner INA226 auf der Power-PCB.

---

# 11. Geplanter Platinenaufbau

## Abmessungen

**100 × 75 mm mit vier Kupferlagen und 1,6 mm Platinenstärke.**

Ich habe eine rechnerische Platzierungsprobe mit den Abmessungen der tatsächlich installierten Footprints durchgeführt. Dabei konnten sämtliche 113 bestückten Bauteile, drei unbestückte Positionen, 16 Testpunkte und vier Befestigungslöcher ohne Überschneidungen untergebracht werden.

Die endgültige Größe hängt noch vom verfügbaren Einbauraum im Radio ab.

### Lagenaufbau

| Lage | Verwendung |
|---|---|
| F.Cu | Bauteile, USB, SPI und Signalleitungen |
| In1.Cu | Durchgehende GND-Fläche |
| In2.Cu | `3V3_AON`-Versorgungsfläche |
| B.Cu | Weitere Signalleitungen und GND |

### Ungefähre Platzierung

Die Koordinaten beziehen sich auf die linke obere Platinenecke und beschreiben die ungefähren Bauteilmitten.

| Bauteil | X | Y |
|---|---:|---:|
| ESP32-S3 | 36 mm | 10,5 mm |
| USB-C | Linke Kante | 21 mm |
| Power-Link | 77 mm | 8 mm |
| Pi-Control | 94 mm | 25 mm |
| Displayanschluss | 50 mm | 29 mm |
| TCA9555 | 49 mm | 40,5 mm |
| Lautstärkeanschluss | 20 mm | 68 mm |
| Tasteranschluss | 50 mm | 68 mm |
| Menüanschluss | 80 mm | 68 mm |

Die ESP-Antenne soll über die obere Platinenkante hinausragen. Alternativ wäre ein kupfer- und bauteilfreier Bereich von mindestens 15 mm um die Antenne erforderlich. USB wird als differentielles Leitungspaar mit 90 Ω Impedanz ausgeführt.

## Wichtige Änderung der Designregeln

Die Designregeln deiner Power-PCB können wir hier nicht unverändert übernehmen.

Bei der Prüfung der Footprints sind folgende Unterschiede aufgefallen.

| Eigenschaft | Power-PCB aktuell | Logic-PCB benötigt |
|---|---:|---:|
| Minimaler Kupferabstand | 0,20 mm | 0,15 mm |
| Kleinste Bohrung | 0,30 mm | 0,20 mm |
| Standard-Signalleitung | 0,20 mm | 0,20–0,25 mm |
| USB-Leiterbahnbreite | – | Gemäß Hersteller-Lagenaufbau |

Die USB-C-Buchse und der USB-Schalter besitzen zwischen benachbarten Pads jeweils nur 0,15 mm Abstand. Das ESP-Footprint besitzt bereits integrierte 0,20-mm-Bohrungen im Massepad.

Diese Fertigungsparameter müssen vor der Bestellung mit dem Leiterplattenhersteller abgeglichen werden.

---

# 12. Testpunkte

| Testpunkt | Netz |
|---|---|
| TP1 | `3V3_AON` |
| TP2 | `GND` |
| TP3 | `ESP_EN` |
| TP4 | `ESP_BOOT` |
| TP5 | `I2C_SDA` |
| TP6 | `I2C_SCL` |
| TP7 | `LED_PWM` |
| TP8 | `PI_SET` |
| TP9 | `PI_POWER_OFF` |
| TP10 | `PI_HALT_N` |
| TP11 | `RUN_CLR_N` |
| TP12 | `USB_VBUS` |
| TP13 | `USB_VBUS_OK` |
| TP14 | `EPD_BUSY` |
| TP15 | `EPD_PWR` |
| TP16 | `PI_RUN_LATCH` |

Wie bei der Powerplatine werden diese als freie Messpads ausgeführt.

---

# 13. Anpassungen der vorhandenen Firmware

Ich habe auch das bestehende PlatformIO-Projekt geprüft.

Die aktuelle Hauptfirmware ist noch auf den klassischen ESP32 ausgelegt. Die separaten Testprojekte verwenden teilweise den ESP32-C6. Die neue Platine benötigt deshalb folgende Anpassungen.

| Bereich | Anpassung |
|---|---|
| PlatformIO | ESP32-S3 mit 32 MB Flash und 16 MB Octal-PSRAM |
| Display | Explizite SPI-Pinbelegung |
| Taster | TCA9555 über I²C |
| Drehgeber | Bestehende Quadraturauswertung übernehmen |
| USB | Native USB-CDC-Kommunikation mit VBUS-Erkennung |
| Monitoring | Drei INA226 |
| Beleuchtung | LEDC-PWM über GPIO1 |
| Standby | Hardwarezustand auslesen und Wake-Eingänge konfigurieren |
| Shutdown | GPIO26-Bestätigung des Raspberry Pi |
| Displayaktualisierung | Eingabeauswertung während längerer Refresh-Vorgänge sicherstellen |

Die bereits verwendeten Bibliotheken GxEPD2 und ArduinoJson können grundsätzlich weiterverwendet werden.

---

# 14. Struktur des neuen KiCad-Projekts

Ich würde das neue Projekt parallel zu `powerpcb` unter `logicpcb` anlegen.

| Schaltplanblatt | Inhalt |
|---|---|
| `01_power_interface` | J1, Versorgung und Monitoring |
| `02_esp32_core` | ESP32, EN, BOOT, UART |
| `03_usb_interface` | USB-C, ESD, Spannungserkennung und Datentrennung |
| `04_pi_power_control` | Optokoppler und Ein-/Ausschaltlogik |
| `05_buttons_encoders` | TCA9555, Taster, Drehgeber und Filter |
| `06_display` | E-Ink-Anschluss und SPI-Beschaltung |

Wir behalten die bisherige Verwendung globaler Netzbezeichner und die Benennungssystematik der Power-PCB bei.

---

# 15. Abschließendes Prüfergebnis

| Prüfung | Status |
|---|---|
| Kompatibilität zum bestehenden J5 | ✅ |
| ESP32-Pinbelegung | ✅ |
| I²C-Adressen | ✅ |
| Strombudget rechnerisch | ✅ |
| Ausgangskapazität des Wandlers | ✅ |
| USB-Spannungserkennung rechnerisch | ✅ |
| Symbol- und Footprint-Pinnummern | ✅ |
| Handlötbare Gehäuse | ✅ |
| Rechnerische Platzierungsprobe | ✅ |
| Stückliste und Mengenabgleich | ✅ |
| Tatsächlicher Einbauraum | Noch auszumessen |
| Displayadapter-Revision | Noch zu bestätigen |
| Einschaltverhalten der Wandler | Hardwaretest erforderlich |
| Abschaltverhalten des Pi 5 | Hardwaretest erforderlich |
| Logic-PCB ERC und DRC | Nach Erstellung in KiCad |

**Mein Fazit:** Der Entwurf ist ausreichend ausgearbeitet, um mit dem eigentlichen KiCad-Schaltplan zu beginnen. Eine Fertigungsfreigabe ist damit noch nicht verbunden.

Ich würde die Logikplatine in dieser Form umsetzen. Insbesondere die gespeicherte Pi-Versorgungsfreigabe, die USB-Trennung und die geschützten Eingänge sind für den späteren dauerhaften Betrieb im Radio sinnvoll.
