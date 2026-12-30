# Inbetriebnahme des Stockholm Radio am 30. Dezember 2026

## Aufbau und Prüfumfang

Die bestückte Power-PCB versorgt den JAB5 über J2 und den Raspberry Pi 5 über J4 und USB-C. Das Netzteil liefert nominell 24 V und 200 W. Die Logic-PCB ist noch nicht bestückt. Ein separater ESP32 übernimmt die Tests an J5.

Beide KiCad-Projekte bestanden am 30.12.2026 die ERC- und DRC-Prüfung mit KiCad 10 auf Fehlerstufe. Es gab keine unverbundenen Pads und keine gemeldeten Abweichungen zwischen Platine und Schaltplan. Warnungen wurden bei diesem Lauf ausgefiltert. Für die Logic-PCB steht die praktische Erprobung aus.

## Störgeräusch bei Bluetooth

Der JAB5 stand auf MASTER. Die Verbindung vom Pi zu J6 bestand aus Flachbandkabel, Wago-Klemmen und Dupont-Leitungen. J6.2 (+5 V) blieb frei. Die separate I²S-Masse war im Verlauf der Fehlersuche getrennt worden. Ob sie beim Taktvergleich wieder verbunden war, ist ungeklärt. Beide Geräte hatten über die Power-PCB gemeinsame Masse.

Bei laufender Bluetooth-Musik trat nach dem Anschließen des Pi ein leises Störgeräusch auf. Nach einer Pause verschwand es nach ungefähr fünf Sekunden. Das Abziehen des gesamten I²S-Kabels beseitigte es ebenfalls. Beim folgenden Hörvergleich blieben Pi, Verstärker und Verkabelung unverändert.

| Schritt | MCLK GPIO4 | BCLK GPIO18 | LRCLK GPIO19 | Höreindruck |
| --- | --- | --- | --- | --- |
| 1 | 12,288 MHz | 3,072 MHz | 48 kHz | Störung hörbar |
| 2 | aus | aus | aus | Störung weg |
| 3 | 12,288 MHz | aus | aus | Störung wie zuvor |
| 4 | aus | aus | aus | Störung weg |

**MCLK allein genügte in diesem Aufbau als Auslöser.** Der Test lokalisiert die Einkopplung noch nicht. Auch die Wago-Verbindungen, die Masseführung und der JAB5 selbst kommen als Einflussfaktoren infrage. Der Versuch erklärt weder den fehlenden Ton im SLAVE-Modus noch die Neustarts des Pi.

Der Pi erzeugt MCLK separat über GPCLK0. Beim Test wurden zuerst radio.service und jab5-pio-audio.service gestoppt und GPIO4 als Eingang konfiguriert. Für Schritt 3 wurde nur GPIO4 auf GPCLK0 geschaltet, anschließend wieder auf Eingang. Beim Stoppen meldete modprobe ein noch belegtes rp1_pio-Modul. Die Ausgänge wurden separat kontrolliert. Beide Dienste blieben für den Bluetooth-Test inaktiv. Die Änderung ist temporär, die Bootkonfiguration blieb unverändert. Im SLAVE-Modus benötigt der JAB5 einen externen MCLK. Den Takt dort nicht im laufenden Betrieb unterbrechen.

### Offene Prüfungen

1. Im spannungsfreien Zustand die Masseleitung an J6.3 prüfen und wiederherstellen. J6.2 bleibt frei. Zuerst mit unverändertem Signalkabel erneut vergleichen.
2. Danach MCLK und GND als kurzes verdrilltes Paar ohne Zwischenklemmen verlegen. Bei gleicher Lautstärke den MASTER-Test wiederholen. Optional in einem eigenen Versuch 33 Ω in Serie direkt am Pi-Ausgang testen.
3. Fehlenden Ton im SLAVE-Modus getrennt prüfen. Der Pi lieferte bei laufender Radiowiedergabe in fünf Stichproben 1.255 von 1.255 I²S-Frames mit Daten ungleich null, ohne Treiberunterlauf. Das ist eine interne Messung am Pi. Die Signalqualität an J6 wurde nicht gemessen.
4. Bei stromlosem Pi trat im SLAVE-Betrieb nach etwa zehn Sekunden ein lautes Störsignal auf. Im Zusammenhang mit J11 wurden Pi-Neustarts beobachtet. Die Ursache ist offen. Weitere Schaltversuche zuerst mit Ersatzlast am Pi-Ausgang durchführen. Die sekündlichen Messwerte schließen kurze Spannungseinbrüche nicht aus.

## Strommessung mit drei INA226

Bei der Erstbestückung verschwand ein Kurzschluss auf 3,3 V nach Nacharbeit an U2. Nach dem Wiedereinlöten stimmten die Versorgungsspannungen. Alle drei Sensoren und ALERT-Leitungen reagierten im Funktionstest. Die Firmware berechnet den Strom für alle Kanäle aus der Shuntspannung mit 5 mΩ, ohne Nullpunktkorrektur.

**Letzte Messreihe** mit JAB5 im MASTER-Modus, Pi eingeschaltet, LED bei 0 %. Mittelwerte aus 15 seriellen Messsätzen. Ob währenddessen Bluetooth-Musik spielte, ist nicht dokumentiert.

| Messpunkt | Spannung | Strom | Leistung |
| --- | ---: | ---: | ---: |
| U1 Gesamt, 0x40 | 24,006 V | 332,4 mA | 7,980 W |
| U2 Verstärker, 0x41 | 24,000 V | 197,3 mA | 4,734 W |
| U3 Pi, 0x44 | 5,096 V | 372,0 mA | 1,896 W |

U2 lag zwischen 197,0 und 197,5 mA. Bei früherer I²S-Wiedergabe zeigte U2 rund 208 mA. Ohne Verstärker an J2 waren es dagegen etwa −18 mA, entsprechend −90 µV am Shunt. Nach Abschaltung des Pi überstieg die gemeldete Verstärkerleistung zeitweise die Gesamtleistung. Die Messungen waren nicht synchron. Die Ursache und die absolute Genauigkeit bleiben offen.

**Nächster U2-Test:** Anlage spannungsfrei machen, J2 abziehen und den Nullpunkt nach dem Einschalten erneut messen. Anschließend eine bekannte Last mit unabhängiger Strommessung vergleichen. Bis dahin keinen festen Offset abziehen. Bei bleibender Abweichung R3, R13, R14 und die Lötstellen an U2 Pin 9 und 10 prüfen.

## ESP32-Test an J5

Die [Testfirmware](../esp32_power_test/src/main.cpp) wurde mit PlatformIO für esp32dev gebaut und auf dem Test-ESP erprobt. Das Board wird über USB versorgt. Die 3,3-V-Ausgänge beider Platinen nicht direkt verbinden.

| J5 | Anschluss |
| --- | --- |
| 1, 2 | 3V3_AON nur für je einen 2,2-kΩ-Pull-up nach SDA bzw. SCL |
| 3, 4 | GND, mindestens eine gemeinsame Masse |
| 5, 6 | SDA GPIO21, SCL GPIO22 |
| 7, 8 | LED-PWM GPIO25, PI_POWER_OFF GPIO26 |
| 9, 10, 11 | ALERT von U1, U2, U3 an GPIO32, GPIO33, GPIO27 |
| 12 | frei |

Build aus dem Hauptverzeichnis mit `pio run -d esp32_power_test`. Die serielle Schnittstelle arbeitet mit 115200 Baud. Befehle mit Enter abschließen.

- `status`, `live`, `pause` und `alert` für Messwerte und Leitungstest.
- `led 0` bis `led 100` für die Helligkeit. Beim Test stieg die Gesamtleistung von 3,87 W auf 16,46 W. Die Pi-Schiene blieb bei rund 5,096 V.
- `pi off` trennt die Versorgung sofort. Erst das Betriebssystem herunterfahren und den Stillstand prüfen. `pi on` aktiviert die Versorgung. Nach einem ESP-Reset ist die Pi-Versorgung ebenfalls aktiv und die LED aus.
