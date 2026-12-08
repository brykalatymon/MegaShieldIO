# ArduShield: I/O shield for a behavioral experiment rig

A custom **Arduino Mega 2560 shield** that replaced a breadboard prototype driving a behavioral neuroscience experiment. It puts every actuator, sync output and sensor of the setup on one compact, reliable board powered from a single 12 V input.

Designed in **EasyEDA**, then manufactured and SMD-assembled by **JLCPCB**. Built during my internship at <!-- TODO: dokładna nazwa instytutu / pracowni --> Polish Academy of Sciences (PAN), Warsaw.

![3D render of the shield](docs/img/pcb-3d.png)

---

## The problem

The experiment was already running, but on a **breadboard**. That setup was unreliable and hard to maintain: loose jumper wires, the Arduino supplying load current, and no proper connectors. My task was to turn this working but fault-prone prototype into a single PCB that meets every requirement of the original setup:

- **5 IR LED outputs** with **PWM brightness control** (a key requirement)
- **4 solenoid valves** (12 V)
- **1 buzzer** output
- **5 TTL outputs** to synchronise with an external device
- a connector for an external **MPR121 capacitive touch sensor**
- a **common GND** output, so external equipment shares the ground reference

## The solution

| Function | Qty | Driver | Connector | Arduino pins |
|---|---|---|---|---|
| IR LEDs (PWM) | 5 | N-MOSFET low-side switch | 3.5 mm terminal block | 7, 6, 5, 4, 3 |
| Solenoid valves (12 V) | 4 | N-MOSFET + Schottky flyback diode | JST XH 2-pin | 13, 12, 11, 10 |
| Buzzer | 1 | N-MOSFET low-side switch | 3.5 mm terminal block | 8 |
| TTL sync outputs (5 V) | 5 | direct + series resistor | BNC | 40, 41, 42, 43, 44 |
| MPR121 touch sensor | 1 | I²C | 4-pin JST-SH 1.0 mm (Qwiic / STEMMA QT pinout) | 20 (SDA), 21 (SCL) |
| Ground for peripherals | 1 | – | 2-pin header | – |
| Power input | 1 | Pololu regulator module, 12 V → 5 V | DC barrel jack | – |

📄 Full schematic: [`hardware/schematic.pdf`](hardware/schematic.pdf) · BOM: [`hardware/bom.csv`](hardware/bom.csv)

## Key design decisions

- **One power input, Arduino offloaded.** 12 V comes in through a barrel jack and feeds the valves directly. An on-board Pololu regulator module makes the 5 V rail for the LEDs, buzzer and sensor. The Arduino drives only logic-level signals and supplies no load current.
- **A MOSFET switch on every load.** Each LED, valve and the buzzer is switched by a logic-level N-MOSFET (AO3400A, SOT-23). Every gate has a series resistor and a 10 kΩ pull-down, so all outputs stay off while the Arduino resets or boots.
- **Flyback protection.** Each solenoid has a B5819W Schottky diode across it to absorb the inductive kickback at turn-off.
- **PWM on all LED channels.** All five LEDs sit on hardware PWM pins and have a 100 Ω series resistor. One channel also has a 1 kΩ multi-turn trimmer for fine manual adjustment of brightness.
- **BNC for TTL.** Sync signals go out on BNC connectors, the lab standard, each with a small series resistor for protection and signal stability.
- **Plug-and-play sensor.** The MPR121 module plugs into a 4-pin JST-SH connector, so no loose wires are needed.
- **Manufacturing-friendly.** All SMD parts (0603 resistors, SOT-23, SOD-123) come from the JLCPCB parts library and were assembled at the factory. Only the regulator module and pin headers were hand-soldered.

## Specifications

| | |
|---|---|
| Target board | Arduino Mega 2560 (shield form factor) |
| Input voltage | 12 V DC |
| PCB | <!-- TODO: liczba warstw -->-layer, <!-- TODO: wymiary --> mm |
| Components | 10× MOSFET, 4× Schottky diode, 32 SMD resistors, 5× BNC, 1× trimmer |
| Assembly | JLCPCB SMT + hand-soldered THT |

## Gallery

| PCB layout (EasyEDA) | Bare PCB from JLCPCB |
|---|---|
| ![PCB layout](docs/img/pcb-layout.png) | ![Bare PCB](docs/img/bare-pcb.jpg) |
| **Bench test: valve, LED and MPR121 connected** | **3D render** |
| ![Assembled test](docs/img/assembled-test.jpg) | ![3D](docs/img/pcb-3d.png) |

## Test firmware

[`firmware/`](firmware/) contains a short PlatformIO test program that exercises every channel. It fades the LEDs (PWM breathing), toggles the valves and TTL outputs, plays a tone on the buzzer, and turns the LEDs off when the MPR121 detects a touch.

```bash
cd firmware
pio run --target upload
pio device monitor   # 115200 baud
```

## Repository structure

```
hardware/
  schematic.pdf        schematic
  bom.csv              bill of materials (LCSC part numbers)
  easyeda/             EasyEDA source files
  gerbers.zip          fabrication files
firmware/              PlatformIO test firmware
docs/img/              photos and renders
```

## My role

I received a working but fault-prone breadboard setup. Everything after that was my own work: gathering requirements from the existing prototype, schematic and component selection, PCB layout, ordering from JLCPCB, hand-soldering and testing on the bench.

<!-- Opcjonalnie: ## What I learned / What I'd improve, 2–4 punkty -->

## Acknowledgements & license

Thanks to <!-- TODO: opiekun / pracownia --> for the opportunity and support.
Hardware released under <!-- TODO: np. CERN-OHL-P-2.0 lub MIT -->.
