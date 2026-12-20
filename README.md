# RFID Door Access Control System

**MFRC522 card reader with EEPROM-stored user database, master-card enrolment, servo lock, auto-relock and brute-force lockout.**

[![Compile firmware](https://github.com/GSKverse/ece-08-rfid-access-control/actions/workflows/compile.yml/badge.svg)](https://github.com/GSKverse/ece-08-rfid-access-control/actions/workflows/compile.yml) ![ECE](https://img.shields.io/badge/ECE-project-0f766e) ![Arduino](https://img.shields.io/badge/-Arduino-00979D) ![C++](https://img.shields.io/badge/-C%2B%2B-00599C) ![RFID 13.56 MHz](https://img.shields.io/badge/-RFID%2013.56%20MHz-6b7280) ![SPI](https://img.shields.io/badge/-SPI-1f2937) ![License: MIT](https://img.shields.io/badge/license-MIT-green)

![System architecture](docs/architecture.svg)

## Overview

An access-control system with the features of a commercial unit: a **user database in EEPROM**
(up to 20 cards), a **master card** that switches into enrolment mode to add or remove cards
without reprogramming, **auto-relock** after 5 s, and a **30 s lockout** after three rejected cards.

### Key features

- MFRC522 over SPI reads 4-byte card UIDs
- Persistent user list in EEPROM (add/remove, compacted)
- Master-card enrolment mode
- Servo deadbolt with timed auto-relock
- Brute-force protection: 3 failures → 30 s lockout
- Distinct LED/buzzer feedback for each event

## Signals

![Animated signal view](docs/signals.svg)

## How it works

**EEPROM layout:** byte 0 holds the number of cards, followed by 4-byte UIDs. Removing a card moves
the last record into the gap, so the list stays packed and lookups stay linear.

**State machine:** normal mode compares the UID against the database; the master card toggles
enrolment mode, where any scanned card is added if unknown or removed if already present.

```mermaid
stateDiagram-v2
    [*] --> Locked
    Locked --> Unlocked: known card
    Unlocked --> Locked: 5 s timeout
    Locked --> Locked: unknown card (fail++)
    Locked --> Lockout: 3 failures
    Lockout --> Locked: 30 s
    Locked --> Enrol: master card
    Enrol --> Locked: master card
```

## Hardware

### Bill of materials

| Qty | Component | Purpose |
|---|---|---|
| 1 | Arduino Uno | Controller |
| 1 | MFRC522 RFID reader + cards | Identification |
| 1 | SG90 servo (or solenoid + MOSFET) | Lock actuator |
| 2 | LEDs (green, red) + 220 Ω | Status |
| 1 | Buzzer | Audio feedback |

### Wiring

![Wiring diagram](docs/wiring.svg)

<details><summary>Pin map</summary>

| Arduino pin | Module | Module pin |
|---|---|---|
| `3.3V` | MFRC522 | 3.3V |
| `D9` | MFRC522 | RST |
| `GND` | MFRC522 | GND |
| `D12` | MFRC522 | MISO |
| `D11` | MFRC522 | MOSI |
| `D13` | MFRC522 | SCK |
| `D10` | MFRC522 | SDA (SS) |
| `5V` | Servo | V+ |
| `GND` | Servo | GND |
| `D3` | Servo | SIG |
| `D5` | Indicators | LED green |
| `D6` | Indicators | LED red |
| `D4` | Indicators | Buzzer |

</details>

## Firmware


| Sketch | Target | Build size (avr-gcc -Os) |
|---|---|---|
| [`firmware/rfid_access/rfid_access.ino`](firmware/rfid_access/rfid_access.ino) | Arduino Uno (ATmega328P) | flash 9848 B (31%), RAM 294 B (14%) |

**Build**

```bash
arduino-cli core install arduino:avr
arduino-cli lib install "MFRC522"
arduino-cli lib install "Servo"
arduino-cli compile --fqbn arduino:avr:uno firmware/rfid_access
```

Every push is compiled automatically by GitHub Actions ([`compile.yml`](.github/workflows/compile.yml)).

### Serial output (115200 baud)

```text
Cards enrolled: 6
UID DE AD BE EF -> enrol mode ON
UID A3 41 7C 9 -> added
UID A3 41 7C 9 -> GRANTED
```

## Verification plan

| Test | Method | Pass criterion |
|---|---|---|
| Enrol/remove | Add 3 cards, remove the middle one | Remaining 2 still granted |
| Lockout | Present 3 unknown cards | 30 s lockout, red LED flashing |
| Power cycle | Unplug and restart | Enrolled cards persist |

## Safety & limitations

Card UIDs can be cloned; for real security use cards with cryptographic authentication (e.g., MIFARE DESFire) and a fail-secure lock with a mechanical override.

## Roadmap

- [ ] Log entries with an RTC to SD card
- [ ] Keypad PIN as a second factor

## Repository layout

```text
.github/workflows/compile.yml
.gitignore
LICENSE
README.md
docs/architecture.svg
docs/signals.svg
docs/wiring.svg
firmware/rfid_access/rfid_access.ino
```

---

**ECE-08 · Electronics & Communication** — ⬅️ Previous: [Bluetooth Home Automation Controller](https://github.com/GSKverse/ece-07-bluetooth-home-automation) · 🏠 [All projects](https://github.com/GSKverse) · Next: [Dual-Axis Solar Tracker](https://github.com/GSKverse/ece-09-dual-axis-solar-tracker) ➡️


<sub>© 2026 Gudipudi Sravan Kumar · MIT License</sub>
