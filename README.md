# Rotator 1.5 – Antennenrotor-Steuerung (Arduino Mega 2560)

Ersatz für die Original-Steuerung eines AC-Rotors. Der Rotor wird über zwei
Relais gesteuert: eines für die Drehrichtung, eines für die Motorleistung.
Die Position wird **rein zeitbasiert** berechnet – es gibt keine
Positionsrückmeldung vom Rotor.

- **Zielvorwahl** per Drehgeber (0–360°)
- **Handbetrieb** über zwei Taster (links/rechts)
- **16×2-LCD** (I²C) für Ist-/Sollposition und Status
- **Kalibrierfunktion** für den mechanischen Nullpunkt
- **Yaesu-kompatible serielle Schnittstelle** (getestet mit N1MM+, DXLab DXView
  und einer eigenen DXRotor-Anwendung)
- Position und Rotationszeit werden im **EEPROM** gespeichert

## Hardware

| Bauteil | Hinweis |
| --- | --- |
| Arduino **Mega 2560** | erforderlich (Pins 20/21 für I²C, 22/23 für Relais) |
| 2 Relaismodule | einpolig, für Richtung und Motorschaltung |
| Drehgeber mit Taster | z. B. KY-040 |
| 2 Taster | für Handbetrieb links/rechts und Kalibrierung |
| LCD 16×2 mit I²C-Adapter | Adresse meist `0x27` oder `0x3F` |
| Transformator | Spannung, bei der der Rotor sicher anläuft (meist 18 V AC) |

Der Sketch ersetzt die komplette Originalsteuerung. Oft lässt sich der
18-V-Trafo des defekten Original-Controllers weiterverwenden. Andernfalls
zuerst die Anlaufspannung des Rotors ermitteln und einen passenden Trafo
besorgen.

## Pinbelegung

| Funktion | Mega-Pin |
| --- | --- |
| Encoder A (CLK) | D3 (Interrupt) |
| Encoder B (DT) | D2 |
| Encoder-Taster (SW) | D4 |
| Taster LEFT | D7 |
| Taster RIGHT | D8 |
| Relais 1 – Richtung | D22 |
| Relais 2 – Trafo/Motor | D23 |
| I²C SDA | 20 |
| I²C SCL | 21 |
| Versorgung | 5 V / GND |

Vorteil dieser Belegung: Der Geber-Eingang A hängt an einem interruptfähigen
Pin, die Relais liegen weit entfernt von USB und I²C.

## Verdrahtung

### Drehgeber

```
CLK (A) → D3
DT  (B) → D2
SW      → D4
+       → 5V
GND     → GND
```

Alle Eingänge sind in der Software auf `INPUT_PULLUP` gesetzt.

> Hinweis: Im [Wiring Diagramm](../Wiring%20Diagramm.pdf) und im Wokwi-Aufbau
> ist zwar die Verbindung CLK → D3 eingezeichnet, im Beschriftungstext steht
> jedoch „CLK (A) → D2“. Maßgeblich ist der Sketch: `PIN_ENC_A` liegt auf **D3**
> und ist der Interrupt-Pin, `PIN_ENC_B` auf **D2**. Wer A/B vertauscht, dreht
> nur die Zählrichtung des Gebers um.

### Taster

```
Taster LEFT  → D7 ↔ GND
Taster RIGHT → D8 ↔ GND
```

### LCD (I²C)

```
VCC → 5V
GND → GND
SDA → Pin 20
SCL → Pin 21
```

> **Wichtig:** Am Mega **nicht** A4/A5 verwenden – das sind dort keine
> I²C-Pins.

### Relaismodule (Steuerseite)

Verwendet werden zwei leistungsarme Relaismodule. Übliche Arduino-Relaismodule
benötigen am VCC-Anschluss eventuell eine externe Versorgung.

| Modul | VCC | GND | IN |
| --- | --- | --- | --- |
| Relais 1 – Richtung | 5 V | GND | D22 |
| Relais 2 – Trafo | 5 V | GND | D23 |

Die Module schalten typischerweise bei **LOW = EIN**. Im Ruhezustand sind beide
Relais aus (`DIR` und `PWR` auf HIGH).

### Relaiskontakte / Rotor

**Relais 1 – Richtung (18 V AC)**

- COM → 18 V AC vom Trafo
- NC → Rotor Pin 1
- NO → Rotor Pin 2
- zweite 18-V-Leitung → direkt zum Rotor

**Relais 2 – Trafo (230 V)**

- Live (L) → COM
- NO → Primärseite Trafo (L)
- Neutral → direkt zum Trafo
- PE (Erde) → Trafo / Gehäuse

Rechtslauf (CW) entspricht `DIR = LOW`, Linkslauf (CCW) `DIR = HIGH`. Dreht der
Rotor verkehrt, NC/NO am Richtungsrelais bzw. Rotor Pin 1/2 tauschen.

> ⚠️ **Sicherheit:** Am Relais 2 liegen 230 V Netzspannung an. Arbeiten nur im
> spannungslosen Zustand, Gehäuse und PE korrekt anschließen. Bei Unsicherheit
> eine Elektrofachkraft hinzuziehen.

## Bedienung

| Bedienelement | Funktion |
| --- | --- |
| Drehgeber drehen | Sollposition in 1°-Schritten (0–359°) |
| Encoder-Taster | Fahrt zur Sollposition starten |
| Taster LEFT | manuell links drehen (solange gedrückt) |
| Taster RIGHT | manuell rechts drehen (solange gedrückt) |
| LEFT + RIGHT (3 s) | automatische Kalibrierung starten |
| LEFT + RIGHT + Encoder-Taster (2 s) | Menü „Rotationszeit“ öffnen |
| Encoder-Taster im Menü | Wert speichern und Menü verlassen |

**Display**

- Zeile 1: `ACT 123°` – berechnete Istposition
- Zeile 2: `SET 045°` – Sollposition, dazu der Status:
  `AUTO` (Zielfahrt), `-->` / `<--` (Handbetrieb), `SET` (steht)
- Startmeldung: `HI3/DL4SDW V1.5`

Fahrten werden erst ab einer Differenz von mehr als 1° ausgelöst. Die
Istposition wird auf 0–360° begrenzt, die Sollposition läuft im Kreis über
0–359°; 360° und 0° sind derselbe Punkt.

## Rotationszeit einstellen

Die Rotationszeit bestimmt die Zeit pro Grad (`msPerDegree = rotationTimeMs / 360`).
Sie ist auf 10–300 s begrenzt, der Standardwert ist **85,1 s** (85100 ms).

1. LEFT, RIGHT und Encoder-Taster gleichzeitig **> 2 s** halten.
2. Das Display zeigt `ROTATION TIME` und den aktuellen Wert.
3. Mit dem Drehgeber in **0,5-s-Schritten** verstellen.
4. Encoder-Taster drücken – der Wert wird übernommen (auch `msPerDegree`) und
   im EEPROM gespeichert.


### Erstinbetriebnahme per Stoppuhr (Alternative)

1. Controller verdrahten, Sketch hochladen.
2. Rotor mit „links“ bis zum Endanschlag fahren (das ist 0°).
3. „Rechts“ gedrückt halten, bis der Rotor stoppt (360°), und die Zeit messen.
4. Zurück nach links fahren und erneut messen. Beide Zeiten sollten gleich
   sein; sonst den Mittelwert bilden.
5. Zeit in Sekunden × 1000 = Rotationszeit in ms – ins Menü eintragen.

Die Rotoren haben eingebaute Endschalter und können nicht überdrehen.

## Kalibrierung

Da es keine Rückmeldung gibt, muss der Rotor regelmäßig neu synchronisiert
werden.

**Automatisch:** LEFT + RIGHT **> 3 s** halten. Der Rotor fährt 90 s nach rechts
(Endanschlag = 360°), wartet 5 s, fährt 90 s nach links (Endanschlag = 0°) und
kehrt anschließend zur vorher eingestellten Sollposition zurück. Das dauert
etwa 5 Minuten; ein Tastendruck bricht die Rückfahrt ab.

**Manuell:** Mit LEFT oder RIGHT bis an den Endanschlag fahren und den Taster
ein paar Sekunden weiter halten. Die Position wird bei 0° bzw. 360° begrenzt
und beim Loslassen gespeichert – damit ist der Nullpunkt wieder definiert.

## Serielle Schnittstelle (Yaesu-kompatibel)

`Serial.begin(1200)`, Befehle mit `\r` oder `\n` abschließen, Groß-/Kleinschreibung
ist egal.

| Befehl | Bedeutung | Antwort |
| --- | --- | --- |
| `C` | Position abfragen | `+0123` (4-stellig, führende Nullen) |
| `S` | Fahrt stoppen | `OK123` (aktuelle Position) |
| `M123` | Zielposition 0–360 anfahren | `OK123` (Zielposition) |

Ungültige Zielwerte (außerhalb 0–360) werden ignoriert. Die Schnittstelle ist
mit N1MM+, DXLab DXView und einer eigenen DXRotor-Anwendung getestet.

## EEPROM

| Adresse | Inhalt | Typ |
| --- | --- | --- |
| 0 | Istposition | `float` |
| 4 | Rotationszeit in ms | `float` |

Beim Start werden beide Werte geprüft: Position nur 0–360, Rotationszeit nur
10 000–300 000 ms, sonst werden Standardwerte (0° / 85 100 ms) verwendet.

## Bibliotheken und Bauen

- `Wire` (im Arduino-Paket enthalten)
- `LiquidCrystal_I2C` (z. B. von Frank de Brabander)
- `EEPROM` (im Arduino-Paket enthalten)

Board: **Arduino Mega or Mega 2560**, Prozessor **ATmega2560**. Weicht die
LCD-Adresse von `0x27` ab, in Zeile 19 anpassen:
`LiquidCrystal_I2C lcd(0x3F, 16, 2);`

## Dateien

- [Rotator_1_5.ino](Rotator_1_5.ino) – Sketch
- [Wiring Diagramm.pdf](../Wiring%20Diagramm.pdf) – Verdrahtungsplan
- [diagram.json](../diagram.json) – Wokwi-Aufbau der Schaltung (Simulation)

## Bekannte Einschränkungen

- Keine Positionsrückmeldung: Die Istposition läuft mit der Zeit auseinander
  (Motordrehzahl, Temperatur, Last). Regelmäßig kalibrieren.
- Der Kalibrierlauf ist fest auf **90 s pro Richtung** programmiert und passt
  nicht zu Rotoren mit deutlich längeren Umdrehungszeiten; hier den Lauf
  anpassen oder manuell kalibrieren.
- Die Position wird bei jedem Stopp ins EEPROM geschrieben – bei sehr
  häufigen Fahrten erhöht das den EEPROM-Verschleiß.
- Während einer Kalibrierung oder im Rotationszeit-Menü ist der Encoder für die
  Zielvorwahl gesperrt.
