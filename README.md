# Rotator 1.5 – Antenna Rotor Controller (Arduino Mega 2560)

Replacement controller for a low-cost TV antenna rotor. The rotor is controlled 
using two relays: one for rotation direction and one for motor power. The rotor 
position is calculated purely based on time; there is no position feedback from 
the rotor.

## License Notice
This software is released under the GNU General Public License v3.0 (GPL-3.0) 
and is provided free of charge. You are free to use, study, modify, and 
redistribute it under the terms of the GPL-3.0 license.

## Features

- **Target preset** via rotary encoder (0–360°)
- **Manual mode** using two push buttons (left/right)
- **16×2 LCD** (I²C) showing current/target position and status
- **Calibration function** for the mechanical zero position
- **Yaesu-compatible serial interface** (tested with N1MM+, DXLab DXView and a
  custom DXRotor application)
- Position and rotation time are stored in **EEPROM**




## Hardware

| Part | Note |
| --- | --- |
| Arduino **Mega 2560** | required (pins 20/21 for I²C, 22/23 for the relays) |
| 2 relay modules | single-pole, for direction and motor switching |
| Rotary encoder with push button | e.g. KY-040 |
| 2 push buttons | for manual left/right and calibration |
| LCD 16×2 with I²C adapter | address usually `0x27` or `0x3F` |
| Transformer | voltage at which the rotator starts reliably (usually 18 V AC) |

The sketch replaces the complete original controller. The 18 V transformer of
the faulty original controller can often be reused. Otherwise, first determine
the voltage at which the rotator starts reliably and obtain a suitable
transformer.

## Pinout

| Function | Mega pin |
| --- | --- |
| Encoder A (CLK) | D3 (interrupt) |
| Encoder B (DT) | D2 |
| Encoder button (SW) | D4 |
| Button LEFT | D7 |
| Button RIGHT | D8 |
| Relay 1 – direction | D22 |
| Relay 2 – transformer/motor | D23 |
| I²C SDA | 20 |
| I²C SCL | 21 |
| Supply | 5 V / GND |

Advantage of this assignment: encoder input A is on an interrupt-capable pin,
and the relays are routed far away from USB and I²C.

## Wiring

### Rotary encoder

```
CLK (A) → D3
DT  (B) → D2
SW      → D4
+       → 5V
GND     → GND
```

All inputs are configured as `INPUT_PULLUP` in software.

> Note: In the [Wiring Diagram](../Wiring%20Diagramm.pdf) and in the Wokwi
> layout the CLK → D3 connection is drawn that way, but the label text says
> "CLK (A) → D2". The sketch is authoritative: `PIN_ENC_A` is on **D3** and is
> the interrupt pin, `PIN_ENC_B` is on **D2**. Swapping A/B only reverses the
> counting direction of the encoder.

### Push buttons

```
Button LEFT  → D7 ↔ GND
Button RIGHT → D8 ↔ GND
```

### LCD (I²C)

```
VCC → 5V
GND → GND
SDA → Pin 20
SCL → Pin 21
```

> **Important:** On the Mega, do **not** use A4/A5 – those are not I²C pins
> there.

### Relay modules (control side)

Two low-power relay modules are used. Standard Arduino relay modules may
require an external supply at VCC.

| Module | VCC | GND | IN |
| --- | --- | --- | --- |
| Relay 1 – direction | 5 V | GND | D22 |
| Relay 2 – transformer | 5 V | GND | D23 |

The modules typically switch with **LOW = ON**. At rest both relays are off
(`DIR` and `PWR` are HIGH).

### Relay contacts / rotator

**Relay 1 – direction (18 V AC)**

- COM → 18 V AC from the transformer
- NC → rotator pin 1
- NO → rotator pin 2
- second 18 V wire → directly to the rotator

**Relay 2 – transformer (230 V)**

- Live (L) → COM
- NO → transformer primary (L)
- Neutral → directly to the transformer
- PE (earth) → transformer / housing

Clockwise (CW) corresponds to `DIR = LOW`, counter-clockwise (CCW) to
`DIR = HIGH`. If the rotator turns the wrong way, swap NC/NO on the direction
relay or rotator pin 1/2.

> ⚠️ **Safety:** Mains voltage (230 V) is present at relay 2. Work only with
> the power disconnected, and connect the housing and PE correctly. If in
> doubt, consult a qualified electrician.

## Operation

| Control | Function |
| --- | --- |
| Turn the encoder | set target position in 1° steps (0–359°) |
| Encoder button | start moving to the target position |
| Button LEFT | manual rotation to the left (while held) |
| Button RIGHT | manual rotation to the right (while held) |
| LEFT + RIGHT (3 s) | start automatic calibration |
| LEFT + RIGHT + encoder button (2 s) | open the "rotation time" menu |
| Encoder button in the menu | save the value and leave the menu |

**Display**

- Line 1: `ACT 123°` – calculated current position
- Line 2: `SET 045°` – target position, plus the status:
  `AUTO` (target move), `-->` / `<--` (manual mode), `SET` (idle)
- Boot message: `HI3/DL4SDW V1.5`

Movement only starts at a difference of more than 1°. The current position is
clamped to 0–360°, the target position wraps around in the range 0–359°; 360°
and 0° are the same point.

## Setting the rotation time

The rotation time defines the time per degree
(`msPerDegree = rotationTimeMs / 360`). It is limited to 10–300 s, the default
is **85.1 s** (85100 ms).

1. Hold LEFT, RIGHT and the encoder button simultaneously for **> 2 s**.
2. The display shows `ROTATION TIME` and the current value.
3. Change it with the encoder in **0.5 s steps**.
4. Press the encoder button – the value is applied (including `msPerDegree`)
   and stored in EEPROM.


### Initial setup with a stopwatch (alternative)

1. Wire the controller and upload the sketch.
2. Drive the rotator "left" to the end stop (this is 0°).
3. Hold "right" until the rotator stops (360°) and measure the time.
4. Drive it back to the left and measure again. Both times should be equal;
   otherwise calculate the average.
5. Time in seconds × 1000 = rotation time in ms – enter it in the menu.

The rotators have built-in limit switches and cannot over-rotate.

## Calibration

Because there is no feedback, the rotator must be re-synchronised regularly.

**Automatic:** Hold LEFT + RIGHT for **> 3 s**. The rotator turns right for 90 s
(end stop = 360°), waits 5 s, turns left for 90 s (end stop = 0°) and then
returns to the previously set target position. This takes about 5 minutes;
pressing a button aborts the return travel.

**Manual:** Drive to the end stop with LEFT or RIGHT and keep the button pressed
for a few more seconds. The position is clamped at 0° or 360° respectively and
stored when the button is released – the zero point is defined again.

## Serial interface (Yaesu-compatible)

`Serial.begin(1200)`, terminate commands with `\r` or `\n`, case does not
matter.

| Command | Meaning | Response |
| --- | --- | --- |
| `C` | query position | `+0123` (4 digits, leading zeros) |
| `S` | stop movement | `OK123` (current position) |
| `M123` | move to target position 0–360 | `OK123` (target position) |

Invalid target values (outside 0–360) are ignored. The interface is tested
with N1MM+, DXLab DXView and a custom DXRotor application.

## EEPROM

| Address | Content | Type |
| --- | --- | --- |
| 0 | current position | `float` |
| 4 | rotation time in ms | `float` |

Both values are validated at startup: position only 0–360, rotation time only
10,000–300,000 ms, otherwise the defaults (0° / 85,100 ms) are used.

## Libraries and building

- `Wire` (included in the Arduino package)
- `LiquidCrystal_I2C` (e.g. by Frank de Brabander)
- `EEPROM` (included in the Arduino package)

Board: **Arduino Mega or Mega 2560**, processor **ATmega2560**. If the LCD
address differs from `0x27`, change it on line 19:
`LiquidCrystal_I2C lcd(0x3F, 16, 2);`

## Files

- [Rotator_1_5.ino](Rotator_1_5.ino) – sketch
- [Wiring Diagramm.pdf](../Wiring%20Diagramm.pdf) – wiring plan
- [diagram.json](../diagram.json) – Wokwi layout of the circuit (simulation)

## Known limitations

- No position feedback: the current position drifts over time (motor speed,
  temperature, load). Calibrate regularly.
- The calibration run is hard-coded to **90 s per direction** and does not
  match rotators with significantly longer rotation times; adjust the run or
  calibrate manually in that case.
- The position is written to EEPROM on every stop – with very frequent moves
  this increases EEPROM wear.
- During calibration or in the rotation-time menu the encoder is locked for
  target preselection.


- **Target preset** via rotary encoder (0–360°)
- **Manual mode** using two push buttons (left/right)
- **16×2 LCD** (I²C) showing current/target position and status
- **Calibration function** for the mechanical zero position
- **Yaesu-compatible serial interface** (tested with N1MM+, DXLab DXView and a
  custom DXRotor application)
- Position and rotation time are stored in **EEPROM**

## Hardware

| Part | Note |
| --- | --- |
| Arduino **Mega 2560** | required (pins 20/21 for I²C, 22/23 for the relays) |
| 2 relay modules | single-pole, for direction and motor switching |
| Rotary encoder with push button | e.g. KY-040 |
| 2 push buttons | for manual left/right and calibration |
| LCD 16×2 with I²C adapter | address usually `0x27` or `0x3F` |
| Transformer | voltage at which the rotator starts reliably (usually 18 V AC) |

The sketch replaces the complete original controller. The 18 V transformer of
the faulty original controller can often be reused. Otherwise, first determine
the voltage at which the rotator starts reliably and obtain a suitable
transformer.

## Pinout

| Function | Mega pin |
| --- | --- |
| Encoder A (CLK) | D3 (interrupt) |
| Encoder B (DT) | D2 |
| Encoder button (SW) | D4 |
| Button LEFT | D7 |
| Button RIGHT | D8 |
| Relay 1 – direction | D22 |
| Relay 2 – transformer/motor | D23 |
| I²C SDA | 20 |
| I²C SCL | 21 |
| Supply | 5 V / GND |

Advantage of this assignment: encoder input A is on an interrupt-capable pin,
and the relays are routed far away from USB and I²C.

## Wiring

### Rotary encoder

```
CLK (A) → D3
DT  (B) → D2
SW      → D4
+       → 5V
GND     → GND
```

All inputs are configured as `INPUT_PULLUP` in software.

> Note: In the [Wiring Diagram](../Wiring%20Diagramm.pdf) and in the Wokwi
> layout the CLK → D3 connection is drawn that way, but the label text says
> "CLK (A) → D2". The sketch is authoritative: `PIN_ENC_A` is on **D3** and is
> the interrupt pin, `PIN_ENC_B` is on **D2**. Swapping A/B only reverses the
> counting direction of the encoder.

### Push buttons

```
Button LEFT  → D7 ↔ GND
Button RIGHT → D8 ↔ GND
```

### LCD (I²C)

```
VCC → 5V
GND → GND
SDA → Pin 20
SCL → Pin 21
```

> **Important:** On the Mega, do **not** use A4/A5 – those are not I²C pins
> there.

### Relay modules (control side)

Two low-power relay modules are used. Standard Arduino relay modules may
require an external supply at VCC.

| Module | VCC | GND | IN |
| --- | --- | --- | --- |
| Relay 1 – direction | 5 V | GND | D22 |
| Relay 2 – transformer | 5 V | GND | D23 |

The modules typically switch with **LOW = ON**. At rest both relays are off
(`DIR` and `PWR` are HIGH).

### Relay contacts / rotator

**Relay 1 – direction (18 V AC)**

- COM → 18 V AC from the transformer
- NC → rotator pin 1
- NO → rotator pin 2
- second 18 V wire → directly to the rotator

**Relay 2 – transformer (230 V)**

- Live (L) → COM
- NO → transformer primary (L)
- Neutral → directly to the transformer
- PE (earth) → transformer / housing

Clockwise (CW) corresponds to `DIR = LOW`, counter-clockwise (CCW) to
`DIR = HIGH`. If the rotator turns the wrong way, swap NC/NO on the direction
relay or rotator pin 1/2.

> ⚠️ **Safety:** Mains voltage (230 V) is present at relay 2. Work only with
> the power disconnected, and connect the housing and PE correctly. If in
> doubt, consult a qualified electrician.

## Operation

| Control | Function |
| --- | --- |
| Turn the encoder | set target position in 1° steps (0–359°) |
| Encoder button | start moving to the target position |
| Button LEFT | manual rotation to the left (while held) |
| Button RIGHT | manual rotation to the right (while held) |
| LEFT + RIGHT (3 s) | start automatic calibration |
| LEFT + RIGHT + encoder button (2 s) | open the "rotation time" menu |
| Encoder button in the menu | save the value and leave the menu |

**Display**

- Line 1: `ACT 123°` – calculated current position
- Line 2: `SET 045°` – target position, plus the status:
  `AUTO` (target move), `-->` / `<--` (manual mode), `SET` (idle)
- Boot message: `HI3/DL4SDW V1.5`

Movement only starts at a difference of more than 1°. The current position is
clamped to 0–360°, the target position wraps around in the range 0–359°; 360°
and 0° are the same point.

## Setting the rotation time

The rotation time defines the time per degree
(`msPerDegree = rotationTimeMs / 360`). It is limited to 10–300 s, the default
is **85.1 s** (85100 ms).

1. Hold LEFT, RIGHT and the encoder button simultaneously for **> 2 s**.
2. The display shows `ROTATION TIME` and the current value.
3. Change it with the encoder in **0.5 s steps**.
4. Press the encoder button – the value is applied (including `msPerDegree`)
   and stored in EEPROM.


### Initial setup with a stopwatch (alternative)

1. Wire the controller and upload the sketch.
2. Drive the rotator "left" to the end stop (this is 0°).
3. Hold "right" until the rotator stops (360°) and measure the time.
4. Drive it back to the left and measure again. Both times should be equal;
   otherwise calculate the average.
5. Time in seconds × 1000 = rotation time in ms – enter it in the menu.

The rotators have built-in limit switches and cannot over-rotate.

## Calibration

Because there is no feedback, the rotator must be re-synchronised regularly.

**Automatic:** Hold LEFT + RIGHT for **> 3 s**. The rotator turns right for 90 s
(end stop = 360°), waits 5 s, turns left for 90 s (end stop = 0°) and then
returns to the previously set target position. This takes about 5 minutes;
pressing a button aborts the return travel.

**Manual:** Drive to the end stop with LEFT or RIGHT and keep the button pressed
for a few more seconds. The position is clamped at 0° or 360° respectively and
stored when the button is released – the zero point is defined again.

## Serial interface (Yaesu-compatible)

`Serial.begin(1200)`, terminate commands with `\r` or `\n`, case does not
matter.

| Command | Meaning | Response |
| --- | --- | --- |
| `C` | query position | `+0123` (4 digits, leading zeros) |
| `S` | stop movement | `OK123` (current position) |
| `M123` | move to target position 0–360 | `OK123` (target position) |

Invalid target values (outside 0–360) are ignored. The interface is tested
with N1MM+, DXLab DXView and a custom DXRotor application.

## EEPROM

| Address | Content | Type |
| --- | --- | --- |
| 0 | current position | `float` |
| 4 | rotation time in ms | `float` |

Both values are validated at startup: position only 0–360, rotation time only
10,000–300,000 ms, otherwise the defaults (0° / 85,100 ms) are used.

## Libraries and building

- `Wire` (included in the Arduino package)
- `LiquidCrystal_I2C` (e.g. by Frank de Brabander)
- `EEPROM` (included in the Arduino package)

Board: **Arduino Mega or Mega 2560**, processor **ATmega2560**. If the LCD
address differs from `0x27`, change it on line 19:
`LiquidCrystal_I2C lcd(0x3F, 16, 2);`

## Files

- [Rotator_1_5.ino](Rotator_1_5.ino) – sketch
- [Wiring Diagramm.pdf](../Wiring%20Diagramm.pdf) – wiring plan
- [diagram.json](../diagram.json) – Wokwi layout of the circuit (simulation)

## Known limitations

- No position feedback: the current position drifts over time (motor speed,
  temperature, load). Calibrate regularly.
- The calibration run is hard-coded to **90 s per direction** and does not
  match rotators with significantly longer rotation times; adjust the run or
  calibrate manually in that case.
- The position is written to EEPROM on every stop – with very frequent moves
  this increases EEPROM wear.
- During calibration or in the rotation-time menu the encoder is locked for
  target preselection.
