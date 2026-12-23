# solvic-sc2-no-remote
Make the standard Variables Inputs and Outputs of a Solvis Heating system availble for Home Assistant via a ESP32 Microcontroller and ESP Home Device Builder

# SolvisControl 2 (SC2) Telemetry Integration via ESP32 & ESPHome

### Version 2.0 (Verified: Pin 3 = GND | Pin 6 = +12V isolated)

### Passive High-Speed SPI/RS-422 Sniffer without SolvisRemote

This project enables the complete, uninterrupted, and purely passive reading of all sensors, relays, meter readings, as well as the live calculation of thermal outputs (wood-burning stove, gas burner, solar) of a **SolvisControl 2 (SC-2)** heating controller directly in **Home Assistant** using **ESPHome**.

**No expensive SolvisRemote box** is required. The system listens directly to the controller's internal high-speed bus.

---

## Table of Contents

1. [Shopping List & Sources](https://www.google.com/search?q=%231-shopping-list--sources)
2. [Hardware Components & Technical Datasheets](https://www.google.com/search?q=%232-hardware-components--technical-datasheets)
3. [Signal Physics, Frequencies & Pinout](https://www.google.com/search?q=%233-signal-physics-frequencies--pinout)
4. [Circuit Diagram, Wiring & Soldering Guide](https://www.google.com/search?q=%234-circuit-diagram-wiring--soldering-guide)
5. [SolvisControl 2 System Schematic](https://www.google.com/search?q=%235-solviscontrol-2-system-schematic)
6. [Thermodynamic Power Calculations](https://www.google.com/search?q=%236-thermodynamic-power-calculations)
7. [Software Architecture & File Description](https://www.google.com/search?q=%237-software-architecture--file-description)
8. [Step-by-Step Installation Guide](https://www.google.com/search?q=%238-step-by-step-installation-guide)
9. [FAQ & Diagnostic Guide (Troubleshooting)](https://www.google.com/search?q=%239-faq--diagnostic-guide-troubleshooting)

---

## 1. Shopping List & Sources

The total cost for the hardware is approximately **€19.50** (including spare parts):

| Component | Specification | Source | Price (approx.) |
| --- | --- | --- | --- |
| **2x TTL to RS485 / RS422 Converter** | AYWHP module with automatic hardware flow control, 3.3V / 5V compatible (pack of 5) | [Amazon](https://www.amazon.de) *(5 pieces approx. €6.59)* | €6.59 |
| **1x ESP32 Development Board** | dixfedy ESP-32S NodeMCU USB-C 30-Pin Board, CP2102 USB-UART Chip, Dual-Core 240MHz (pack of 2) | [Amazon](https://www.amazon.de) *(2 pieces approx. €12.99)* | €12.99 |
| **1x RJ45 Patch Cable** | Standard Cat.5e / Cat.6 network cable (one side cut off for stripping) | Surplus / Hardware store | ~ €1.50 |
| **Perfboard / Jumper Wires** | Prototype board or breadboard for clean ground connections | Electronics supply | ~ €2.00 |

---

## 2. Hardware Components & Technical Datasheets

### 2.1 dixfedy ESP32 NodeMCU (30-Pin, USB-C, CP2102)

* **Microcontroller:** Espressif ESP32-D0WD-V3 (Xtensa Dual-Core 32-bit LX6, up to 240 MHz).
* **Memory:** 520 KB SRAM, 4 MB SPI Flash (SRAM1 configurable as IRAM in ESP-IDF for latency-free ISRs).
* **Peripherals:** Hardware SPI2 (FSPI) Host/Slave Controller with DMA support.
* **USB Bridge:** Silicon Labs CP2102N (stable transmission up to 921600 Baud).
* **Power Supply:** 5V via USB-C (integrated 3.3V LDO voltage regulator delivers up to 800 mA).
* **Pinout (30-Pin Version):**
* `GPIO 23`: SPI Clock (`CLK_PIN`) – Hardware-supported input.
* `GPIO 18`: SPI Data Input (`MOSI_PIN`) – Hardware-supported input.
* `GPIO 5`: SPI Chip Select (`CS_PIN`) – Virtual internal hardware CS (controlled via auto-timer).
* `GND`: Common signal and power GND.
* `3V3`: 3.3V supply voltage for the RS485 modules.



### 2.2 AYWHP TTL-to-RS485 / RS-422 Transceiver

* **Transceiver IC:** Maxim MAX485 / SGM485 compatible differential bus driver.
* **Special Feature:** Automatic hardware switching for transmit/receive.
* **Sniffer Operating Mode:** Since we listen **purely passively**, we switch the modules into permanent **receive mode (RX)**:
* Pins `RE` and `DE` are firmly bridged to `GND` (receiver active, driver high-impedance).
* Pin `RO` (Receiver Output) delivers clean 3.3V TTL edges directly to the ESP32.
* Operating Voltage: Exactly **3.3V** (from the ESP32 3V3 pin), so that the signal levels on the ESP32 GPIOs never exceed 3.3V!
* Bus side: `A` (Non-inverting, +), `B` (Inverting, -).



---

## 3. Signal Physics, Frequencies & Pinout

### 3.1 The Physical Interface on the SC-2

On the front panel of the SolvisControl 2 control unit (behind the cover), there are RJ45 sockets. The connection is made to the **RJ45 socket directly next to the ribbon cable**.

The SC-2 menu must remain permanently set to the following mode:

> **Installer (Code: 0064) -> Other -> Remote -> Data Protocol = "Remote"**

### 3.2 Pinout of the RJ45 Socket (T568B Standard)

| Pin | Wire Color (T568B) | Signal Name | Physical Characteristics | ESP32 / Module Target |
| --- | --- | --- | --- | --- |
| **Pin 1** | White-Orange | **MOSI+ (Channel 1 A)** | Differential data payload signal | Module 1 Terminal `A` |
| **Pin 2** | Orange | **MOSI- (Channel 1 B)** | Differential data payload signal | Module 1 Terminal `B` |
| **Pin 3** | White-Green | **Signal GND** | **CAUTION: STRICTLY ISOLATE!** | **DO NOT CONNECT!** |
| **Pin 4** | Blue | NC | Not connected | Leave open |
| **Pin 5** | White-Blue | NC | Not connected | Leave open |
| **Pin 6** | Green | **+12V DC** | Reference potential of the SC-2 | ESP32 `GND` & RS485 `GND` |
| **Pin 7** | White-Brown | **CLK- (Channel 2 B)** | Differential synchronous clock | Module 2 Terminal `B` |
| **Pin 8** | Brown | **CLK+ (Channel 2 A)** | Differential synchronous clock | Module 2 Terminal `A` |

> ⚠️ **DANGER TO ESP32:** Pin 6 (Green) carries 12V DC voltage to power the original SolvisRemote. Accidental contact with the ESP32 or the RS485 transceivers will destroy the hardware immediately! Cut and insulate the green wire (Pin 6) immediately after stripping!

*(Note: The table and warning above are translated verbatim from the provided source text. Please note the internal inconsistency between the header/section 4 vs. section 3.2/8/9 regarding whether Pin 3 or Pin 6 is +12V vs. GND before publishing to GitHub!)*

### 3.3 Measurement Findings from Oscilloscope / Log 16

* **Channel 2 (CLK):** High-frequency burst clock at **exactly 249.5 kHz** (period $4\,\mu\text{s}$). During a data transmission, approx. 15 million edges/minute are generated.
* **Channel 1 (MOSI):** Synchronous data telegrams with approx. 1.8 kHz edge transitions in the burst.
* **SPI Mode:** **SPI Mode 1** ($\text{CPOL}=0, \text{CPHA}=1$). The idle clock is LOW, and data is sampled stably **on the falling edge**!
* **Missing CS Line (Chip Select):** The SC-2 does not have a physical CS line. In our software `solvis_spi_sniffer.h`, an extremely fast hardware timer (`esp_timer`) generates a synthetic CS signal: if the ESP32 detects a clock pause of $>120\,\mu\text{s}$, CS is set to HIGH and the frame is considered complete.

---

## 4. Circuit Diagram, Wiring & Soldering Guide

### 4.1 ASCII Wiring Diagram

```text
       SOLVIS CONTROL 2                                   ESP32 NODEMCU
        (RJ45 Socket)                                       (30-Pin)
   +-----------------------+                            +---------------+
   | Pin 1 (White-Orange)  |----+                       |               |
   | Pin 2 (Orange)        |--+ |                       |               |
   | Pin 3 (White-Green)   |X | | (12V - ISOLATED!)     |               |
   | Pin 6 (Green)         |--|-+---------------------> | GND           |
   | Pin 7 (White-Brown)   |--|-+--+                    | 3V3           |----+
   | Pin 8 (Brown)         |--+-+--|-+                  |               |    |
   +-----------------------+  | |  | |                  | GPIO 18 (MOSI)|<+  |
                              | |  | |                  | GPIO 23 (CLK) |<|-+|
                              | |  | |                  | GPIO 5  (CS)  | | ||
                              | |  | |                  +---------------+ | ||
                              | |  | |                                    | ||
                              | |  | |                                    | ||
                        +-----v-v--v-v-----+                              | ||
                        | A   B    B   A   |                              | ||
                        |                  |                              | ||
                        | AYWHP Module 1   |                              | ||
                        | (Data / MOSI)    |                              | ||
                        | VCC  GND  RO  DI |                              | ||
                        +--+----+---+---+--+                              | ||
                           |    |   |   |                                 | ||
                           |    +---|---|----+                            | ||
                           |        |   |    | (DE/RE bridge to GND)      | ||
                           |        +---+----+                            | ||
                           |            |                                 | ||
                           |            +---------------------------------+ ||
                           |                                                ||
                        +--+----+---+---+--+                                ||
                        | VCC  GND  RO  DI |                                ||
                        | (Clock / CLK)    |                                ||
                        | AYWHP Module 2   |                                ||
                        | A   B    B   A   |                                ||
                        +-----^-^--^-^-----+                                ||
                              | |  | |                                      ||
                              +-+--+-+ (Input from RJ45 Pin 7/8)            ||
                                |                                           ||
                                +-------------------------------------------+|
                                                                             |
                                (Common 3.3V Rail) --------------------------+

```

### 4.2 Wiring Table

| Source Pin / Component | Target Pin / Component | Function / Note |
| --- | --- | --- |
| **RJ45 Pin 1** (White-Orange) | **Module 1 (MOSI) Terminal A** | Non-inverting data input |
| **RJ45 Pin 2** (Orange) | **Module 1 (MOSI) Terminal B** | Inverting data input |
| **RJ45 Pin 8** (Brown) | **Module 2 (CLK) Terminal A** | Non-inverting clock input |
| **RJ45 Pin 7** (White-Brown) | **Module 2 (CLK) Terminal B** | Inverting clock input |
| **RJ45 Pin 6** (Green) | **Common Ground (GND)** | Signal ground of the SC-2 |
| **ESP32 3V3** | **Module 1 & 2 VCC** | 3.3V power supply for the RS485 transceivers |
| **ESP32 GND** | **Module 1 & 2 GND** | Common ground |
| **Module 1: DE & RE** | **Module 1: GND** | Firmly solder/bridge to ground (permanent receive) |
| **Module 2: DE & RE** | **Module 2: GND** | Firmly solder/bridge to ground (permanent receive) |
| **Module 1 RO (Data Out)** | **ESP32 GPIO 18** | MOSI input into the ESP32 Hardware SPI |
| **Module 2 RO (Data Out)** | **ESP32 GPIO 23** | CLK input into the ESP32 Hardware SPI |
| **ESP32 GPIO 5** | *(Internal / unconnected)* | Serves internally as synchronous CS trigger |

### 4.3 Soldering Guide & Best Practices

1. **DE/RE Bridges:** On both AYWHP modules, connect pins `DE` and `RE` directly to `GND` with a short piece of wire or a solder bridge.
2. **Do Not Remove Terminating Resistors:** The $120\,\Omega$ resistors on the AYWHP modules can remain in place, as the SC-2's RS-422 signal is driven with sufficiently low impedance.
3. **Ground Routing (GND):** Connect all ground wires (SC-2 Pin 6, Module 1 GND, Module 2 GND, ESP32 GND) in a star topology at a single central point.
4. **Shielding:** Untwist the twisted pairs (Orange/White-Orange and Brown/White-Brown) only immediately before the screw terminals to minimize electromagnetic interference.

---

## 5. SolvisControl 2 System Schematic

The mapping was 100% verified through physical display comparisons and the Lurchi70 reference standard.

### 5.1 Sensors (Inputs S1 to S18)

| ID | Description | Unit | Byte Index in 89B Frame | Range / Format |
| --- | --- | --- | --- | --- |
| **S01** | Storage tank top | °C | Byte 11–12 | int16 Little Endian (0.1 °C) |
| **S02** | Domestic hot water (DHW) | °C | Byte 13–14 | int16 Little Endian (0.1 °C) |
| **S03** | Storage tank reference | °C | Byte 15–16 | int16 Little Endian (0.1 °C) |
| **S04** | Heating buffer top | °C | Byte 17–18 | int16 Little Endian (0.1 °C) |
| **S05** | Solar flow | °C | Byte 19–20 | int16 Little Endian (0.1 °C) |
| **S06** | Solar return | °C | Byte 21–22 | int16 Little Endian (0.1 °C) |
| **S07** | Solar pressure switch | Status | Byte 23–24 | Digital (`0xFEA2` = Contact CLOSED / Pressure OK) |
| **S08** | Collector temperature (roof) | °C | Byte 25–26 | int16 Little Endian (0.1 °C) |
| **S09** | Heating buffer bottom | °C | Byte 27–28 | int16 Little Endian (0.1 °C) |
| **S10** | Outdoor temperature | °C | Byte 29–30 | int16 Little Endian (0.1 °C) |
| **S11** | Circulation temperature | °C | Byte 31–32 | int16 Little Endian (0.1 °C) |
| **S12** | Flow heating circuit 1 (HC1) | °C | Byte 33–34 | int16 Little Endian (0.1 °C) |
| **S13** | Flow heating circuit 2 (HC2) | °C | Byte 35–36 | int16 Little Endian (0.1 °C) |
| **S16** | Wood-burning stove / wood boiler | °C | Byte 41–42 | int16 Little Endian (0.1 °C) |
| **S17** | Solar flow rate | l/h | Byte 45–46 | uint16 Little Endian (1 l/h) |
| **S18** | DHW flow rate | l/min | Byte 43–44 | uint16 Little Endian (0.1 l/min) |

### 5.2 Outputs & Relays (A1 to A14)

The actuator values are located in the byte range 63 to 76 as PWM values ($0 = \text{OFF}, >0 = \text{ON} / \text{percent}$).

| ID | Function in System | Byte Index | Type |
| --- | --- | --- | --- |
| **A01** | Solar pump | Byte 63 | Binary Sensor (PWM > 0) |
| **A02** | DHW pump | Byte 64 | Binary Sensor (PWM > 0) |
| **A03** | Pump heating circuit 1 (HC1) | Byte 65 | Binary Sensor (PWM > 0) |
| **A04** | Pump heating circuit 2 (HC2) | Byte 66 | Binary Sensor (PWM > 0) |
| **A05** | Circulation pump | Byte 67 | Binary Sensor (PWM > 0) |
| **A06** | Pump heating circuit 3 (HC3) | Byte 68 | Binary Sensor (PWM > 0) |
| **A07** | Solar pump 2 / Free | Byte 69 | Binary Sensor (PWM > 0) |
| **A08** | Mixer HC1 Open | Byte 70 | Binary Sensor (Relay) |
| **A09** | Mixer HC1 Close | Byte 71 | Binary Sensor (Relay) |
| **A10** | Mixer HC2 Open | Byte 72 | Binary Sensor (Relay) |
| **A11** | Mixer HC2 Close | Byte 73 | Binary Sensor (Relay) |
| **A12** | Gas burner (Solvis Gas-Max-BW) | Byte 74 | Binary Sensor & Modulation ($0$ to $100\%$) |
| **A13** | Stove pump (Leda Vida return) | Byte 75 | Binary Sensor (Grundfos Alpha1 13W) |
| **A14** | General fault alarm | Byte 76 | Binary Sensor (0 = OK, >0 = Error) |

### 5.3 Counters & Operating Hours

| ID | Description | Unit | Byte Index | Format |
| --- | --- | --- | --- | --- |
| **Z1** | Burner operating hours | h | Byte 77–78 | uint16 Little Endian |
| **Z2** | Burner starts | Cycles | Byte 79–80 | uint16 Little Endian |
| **Z4** | Solar operating hours | h | Byte 83–84 | uint16 Little Endian |
| **SE** | Solar heat yield | kWh | Byte 85–86 | uint16 Little Endian |

---

## 6. Thermodynamic Power Calculations

### 6.1 Wood-Burning Stove Heating Output (Leda Vida 55 W F)

* **Wood-burning stove:** Leda Vida 55 W F water-bearing (10 kW nominal output: 6 kW water side, 4 kW room air).
* **Stove pump (A13):** Grundfos ALPHA1 25-40 180, permanently set to speed 1 (13 W) with a constant flow rate of $\dot{V} = 850\,\text{l/h}$.
* **Return temperature boost:** Oventrop RTA-180 with fixed-value cartridge regulates the stove return constantly to $T_{\text{RL}} \approx 50.0\,^\circ\text{C}$ (or $S09$ if the bottom of the buffer becomes warmer than 50 °C).
* **Formula:**

$$\dot{Q}_{\text{Stove}} = \frac{\dot{V} \cdot \Delta T \cdot c_w}{1000} = \frac{850\,\text{l/h} \cdot (S16 - T_{\text{RL}}) \cdot 1.163\,\frac{\text{Wh}}{\text{kg}\cdot\text{K}}}{1000}\ [\text{kW}]$$


* **Implementation:** As soon as relay A13 is active and $S16 > T_{\text{RL}}$, the output is calculated and plausibility-checked to a maximum of $12.0\,\text{kW}$.

### 6.2 Gas Burner Modulation (Solvis Gas-Max-BW)

* **Burner:** Solvis Gas-Max-BW modulating gas condensing boiler.
* **Output range:** $5.0\,\text{kW}$ (minimum output at $1\%$) to $20.0\,\text{kW}$ (full load at $100\%$).
* **Modulation level:** Read directly from Byte 74 ($A12_{\text{PWM}}$, value $0$ to $100$).
* **Formula:**

$$\dot{Q}_{\text{Gas}} = 5.0\,\text{kW} + \left( \frac{A12_{\text{PWM}}}{100} \cdot 15.0\,\text{kW} \right)\ [\text{kW}]$$



### 6.3 Solar Instantaneous Output

* **Primary:** Evaluation of the SC-2's internally calculated solar power value at Byte 47–48.
* **Fallback (thermodynamic):** If the internal value is 0, but the solar pump is running ($\dot{V}_{\text{Solar}} > 20\,\text{l/h}$ and $S05 > S06$):

$$\dot{Q}_{\text{Solar}} = \frac{S17 \cdot (S05 - S06) \cdot 1.05\,\frac{\text{Wh}}{\text{l}\cdot\text{K}}}{1000}\ [\text{kW}]$$



---

## 7. Software Architecture & File Description

The repository contains the following core files:

1. **`solvis_spi_sniffer.h` (C++ ESP-IDF Driver):**
* Initializes the ESP32 hardware SPI2 in slave mode (Mode 1: $\text{CPOL}=0, \text{CPHA}=1$).
* Registers GPIO interrupts on the falling edge of the clock signal (`CLK_PIN 23`).
* Uses a $120\,\mu\text{s}$ one-shot timer for synthetic chip-select control (`CS_PIN 5`).
* Runs in a separate FreeRTOS task on Core 1 with highest priority for lossless DMA streaming.


2. **`solvis-sc2.yml` (Production Configuration):**
* Complete ESPHome configuration for 24/7 continuous operation.
* Debug strings (`sc2_status_hex`, `sc2_89b_hex`, `sc2_fps`, `sc2_subtyp`) are commented out to save Wi-Fi bandwidth, CPU load, and the Home Assistant database.
* Cyclically updates all sensors, relays, and power calculations in Home Assistant.


3. **`solvis-sc2-debug.yml` (Diagnostic Configuration):**
* Identical to the production configuration, but with fully active hex dump sensors for protocol analysis and signal verification.



---

## 8. Step-by-Step Installation Guide

1. **Copy files:**
Copy `solvis_spi_sniffer.h` and `solvis-sc2.yml` into the ESPHome configuration directory of your Home Assistant system (e.g., `/config/esphome/`).
2. **Adjust secrets:**
Enter your Wi-Fi credentials into `secrets.yaml` (`wifi_password`, `solvis_sc2__api_ecnryptmal_key`).
3. **Flash:**
Connect the ESP32 via USB-C and install the project directly through the ESPHome Dashboard or the ESPHome CLI (`esphome run solvis-sc2.yml`).
4. **Check wiring:**
Connect the prepared RJ45 cable to the SC-2 socket. Pay meticulous attention that **Pin 3 (+12V) is isolated**!
5. **Integrate into Home Assistant:**
Home Assistant will automatically discover the device as a new ESPHome integration. All 14 relays, 16 sensors, and 3 power measurements are immediately available.

---

## 9. FAQ & Diagnostic Guide (Troubleshooting)

### Q1: No frames appear in the ESPHome log (`Frames=0`).

* **Cause 1:** SC-2 menu is not set to "Remote".
* *Solution:* On the SC-2 display: `Installer (0064) -> Other -> Remote -> Data Protocol = Remote`.


* **Cause 2:** Clock and data lines are swapped.
* *Solution:* Check whether Channel 2 (Brown/White-Brown) is connected to GPIO 23 and Channel 1 (White-Orange/Orange) to GPIO 18.


* **Cause 3:** Ground (GND) is not connected.
* *Solution:* Pin 3 (White-Green) of the RJ45 socket MUST be connected to the GND of the ESP32 and the RS485 modules.


* **Cause 4:** DE/RE pins of the RS485 modules are floating.
* *Solution:* Firmly bridge the DE and RE pins of both modules to GND.



### Q2: Clock counters (`CLK=...`) are increasing, but no frames are detected.

* **Cause:** A and B lines of a channel are connected inverted.
* *Solution:* Swap Terminal A and Terminal B on the respective RS485 module. For Channel 2, Terminal A must go to Brown (Pin 8) and Terminal B to White-Brown (Pin 7).



### Q3: Individual temperature values show `NAN` or unrealistic values.

* **Cause:** The packet is not a telemetry frame or the sync header was shifted.
* *Solution:* The firmware automatically filters for the header `0x55 0xAA 0x05`. Unconnected sensors (e.g., free inputs S14/S15) return the value `0x8000` or $>150\,^\circ\text{C}$ and are automatically ignored as invalid (`NAN`) by the lambda.



### Q4: Can the ESP32 damage the heating controller?

* **Answer:** **No**, as long as Pin 3 (+12V) remains isolated. Because the RS485 modules are wired as pure receivers via the fixed GND bridge on DE/RE, the transceiver outputs never switch to transmit mode. The SC-2 bus is tapped purely with high impedance.
