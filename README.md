# Data Entry Panel — STM32 Blue Pill Hardware Test Firmware

Modular PlatformIO (Arduino framework) bring-up and test firmware for the **Data Entry Panel** board built around an **STM32F103C8T6 (Blue Pill)** MCU.

It tests and coordinates:
- **1 × 16x2 Parallel LCD** (HD44780, 4-bit mode on `PA1–PA7`)
- **3 × PCA9685PW** 16-channel PWM LED drivers (`0x40`, `0x41`, `0x42` — 48 channels total)
- **1 × IS31IO7326** 8×5 debounced I2C key-scan matrix controller (`0x58` — 40 buttons, `BTN1–BTN40`)
- **Interactive UART1 CLI** (`Serial1` on `PA9`/`PA10` @ `9600` baud) with ANSI color output

---

## Repository Branches

| Branch | Purpose |
| :--- | :--- |
| **`Data_Entery_Test`** *(current)* | Data Entry Panel test firmware (`16x2 LCD` + `3x PCA9685PW` + `1x IS31IO7326`) |
| **`Gunner_test`** | Gunner Console V2.1 modular firmware (`20 GPIO switches` + `5-pos rotary` + `3x PCA9685PW` + `TCA8418`) |
| **`master`** | Base branch matching Gunner Console V2.1 |

---

## Hardware Pinout

### 1. STM32F103C8T6 (Blue Pill) Pin Allocation

| STM32 Pin | Function | Peripheral / Signal | Notes |
| :--- | :--- | :--- | :--- |
| **`PA1`** | GPIO Output (`LOW`) | LCD `RW` | Held `LOW` for write-only HD44780 mode (`J2` Pin 5) |
| **`PA2`** | GPIO Output | LCD `RS` | Register Select (`J2` Pin 4) |
| **`PA3`** | GPIO Output | LCD `EN` | Enable strobe (`J2` Pin 6) |
| **`PA4`** | GPIO Output | LCD `D4` | 4-bit data bus (`J3` Pin 6) |
| **`PA5`** | GPIO Output | LCD `D5` | 4-bit data bus (`J3` Pin 5) |
| **`PA6`** | GPIO Output | LCD `D6` | 4-bit data bus (`J3` Pin 4) |
| **`PA7`** | GPIO Output | LCD `D7` | 4-bit data bus (`J3` Pin 3) |
| **`PA9`** | `USART1_TX` | `Serial1` TX | Connect to USB-TTL adapter RX (`9600 8N1`) |
| **`PA10`** | `USART1_RX` | `Serial1` RX | Connect to USB-TTL adapter TX (`9600 8N1`) |
| **`PA13`** | `SWDIO` | ST-Link SWD | Programming & debugging |
| **`PA14`** | `SWCLK` | ST-Link SWD | Programming & debugging |
| **`PB6`** | `I2C1_SCL` | I2C Bus Clock | Shared by `IS31IO7326` + `3x PCA9685PW` (external pull-up) |
| **`PB7`** | `I2C1_SDA` | I2C Bus Data | Shared by `IS31IO7326` + `3x PCA9685PW` (external pull-up) |
| **`PC13`** | `LED_BUILTIN` | Heartbeat LED | Onboard Blue Pill LED (active `LOW`, 1 Hz blink) |

---

### 2. 16x2 Parallel LCD Connector Pinout

The LCD operates in **4-bit mode** (`D0–D3` unused) with contrast set via potentiometer header `J1`.

| Connector | Pin | Net / Signal | LCD Pin # | LCD Symbol | Function |
| :--- | :---: | :--- | :---: | :--- | :--- |
| **`J1`** (POT) | 1 | `GND` | — | — | Contrast pot ground |
| **`J1`** (POT) | 2 | `POT` | 3 | `V0` | Contrast wiper voltage |
| **`J1`** (POT) | 3 | `5V` | — | — | Contrast pot +5V |
| **`J2`** (LCD CONN. 1) | 1 | `GND` | 1 | `VSS` | Ground |
| **`J2`** (LCD CONN. 1) | 2 | `5V` | 2 | `VDD` | Logic supply (+5V) |
| **`J2`** (LCD CONN. 1) | 3 | `POT` | 3 | `V0` | Contrast input |
| **`J2`** (LCD CONN. 1) | 4 | `RS / PA2` | 4 | `RS` | Register Select |
| **`J2`** (LCD CONN. 1) | 5 | `RW / PA1` | 5 | `RW` | Read/Write (driven `LOW` in firmware) |
| **`J2`** (LCD CONN. 1) | 6 | `EN / PA3` | 6 | `E` | Enable |
| **`J3`** (LCD CONN. 2) | 1 | `GND` | 16 | `K` | Backlight cathode (GND) |
| **`J3`** (LCD CONN. 2) | 2 | `5V` | 15 | `A` | Backlight anode (+5V) |
| **`J3`** (LCD CONN. 2) | 3 | `D7 / PA7` | 14 | `D7` | Data bit 7 |
| **`J3`** (LCD CONN. 2) | 4 | `D6 / PA6` | 13 | `D6` | Data bit 6 |
| **`J3`** (LCD CONN. 2) | 5 | `D5 / PA5` | 12 | `D5` | Data bit 5 |
| **`J3`** (LCD CONN. 2) | 6 | `D4 / PA4` | 11 | `D4` | Data bit 4 |

---

### 3. I2C Bus Configuration & Device Address Map

- **Bus:** `I2C1` (`PB6` SCL / `PB7` SDA)
- **Mode & Speed:** Fast Mode — **400 kHz** (`I2C_CLOCK_HZ = 400000UL`, the maximum shared speed for both STM32F103 `I2C1` and `IS31IO7326`; `PCA9685PW` supports up to 1 MHz). `Wire.setClock(I2C_CLOCK_HZ)` is applied after `Wire.begin()` and re-applied after each `Adafruit_PWMServoDriver::begin()` call (since that library calls `Wire.begin()` internally, which otherwise resets STM32 `I2C1` to 100 kHz).

| 7-Bit I2C Address | Device | Hardware Strapping / Role |
| :---: | :--- | :--- |
| **`0x40`** | `PCA9685PW #1` | Drives `COL0` & `COL1` button LEDs (`LED00–LED15`, Global CH `00–15`) |
| **`0x41`** | `PCA9685PW #2` | Drives `COL2` & `COL3` button LEDs (`LED00–LED15`, Global CH `16–31`) |
| **`0x42`** | `PCA9685PW #3` | Drives `COL4` button LEDs (`LED00–LED07`, Global CH `32–39`; `LED08–15` spare) |
| **`0x58`** | `IS31IO7326` | 8×5 Keypad Controller (`AD1=GND`, `AD0=GND`; firmware also checks `0x59–0x5B` fallback) |
| **`0x70`** | `PCA9685 All-Call` | Default PCA9685 broadcast address (shows up during I2C scan) |

---

### 4. IS31IO7326 Keypad Matrix Wiring

| IS31IO7326 Pins | Matrix Net | Direction / Notes |
| :--- | :--- | :--- |
| **`PP0–PP7`** (QFN pins `1–4`, `14–17`) | `ROW0–ROW7` | Push-pull scan outputs (8 rows) |
| **`OD0–OD4`** (QFN pins `5–8`, `10`) | `COL0–COL4` | Open-drain sense inputs with external 100 kΩ pull-ups (5 columns) |
| **`OD5–OD7`** (QFN pins `11–13`) | Unused | Pull up to `VCC` (firmware warns if an event arrives on `C5–C7`) |
| **`AD1`, `AD0`** (QFN pins `24`, `18`) | `GND`, `GND` | Selects 7-bit I2C address `0x58` (`0b10110[AD1][AD0]`) |
| **`INT`**, **`RST`** (QFN pins `22`, `23`) | External pull-ups | Not wired to MCU; firmware polls register `0x10` every `5 ms` |

#### Key Event Encoding & `K0` (`BTN1`) Release Handling
- **Key Status Register (`0x10`):** `Bit 7 = DN` (more events queued), `Bit 6 = KS` (`1` = press, `0` = release), `Bits 5:0 = KM = (OD_index << 3) | PP_index`.
- **Configuration Register (`0x08`):** Initialized to `0x15` (`DE=1` 100 ns glitch filter, `SD=0` 16 ms double debounce, `LE=1` long-press repeat, `LT=01` 40 ms repeat interval).
- Because `INT` is not connected to an MCU GPIO, reading `0x10` returns `0x00` both when the queue is empty and when `K0` (`PP0-OD0` / `BTN1`) is released alone (`DN=0`). Enabling `LE=1` (`LT=40 ms`) lets the firmware track `BTN1` hold repeats and automatically emit a `RELEASE` event after `180 ms` (`IS31IO7326_K0_RELEASE_TIMEOUT_MS`) once repeats stop.

---

### 5. Button Matrix (`BTN1–BTN40`) to PCA9685PW LED Map

Button numbering is row-major: `BTN = (row * 5) + col + 1`.

**Channel mapping rules** (`LedController::mapButtonToLed()`):
- **`COL0` & `COL1`** → `0x40`, local channel `row * 2 + col` (even channels = `COL0`, odd channels = `COL1`)
- **`COL2` & `COL3`** → `0x41`, local channel `row * 2 + (col - 2)` (even channels = `COL2`, odd channels = `COL3`)
- **`COL4`** → `0x42`, local channel `row` (`LED00–LED07`)

| Matrix Row | `COL0` (`0x40`) | `COL1` (`0x40`) | `COL2` (`0x41`) | `COL3` (`0x41`) | `COL4` (`0x42`) |
| :---: | :--- | :--- | :--- | :--- | :--- |
| **`ROW0`** | `BTN01` → `0x40 LED00` | `BTN02` → `0x40 LED01` | `BTN03` → `0x41 LED00` | `BTN04` → `0x41 LED01` | `BTN05` → `0x42 LED00` |
| **`ROW1`** | `BTN06` → `0x40 LED02` | `BTN07` → `0x40 LED03` | `BTN08` → `0x41 LED02` | `BTN09` → `0x41 LED03` | `BTN10` → `0x42 LED01` |
| **`ROW2`** | `BTN11` → `0x40 LED04` | `BTN12` → `0x40 LED05` | `BTN13` → `0x41 LED04` | `BTN14` → `0x41 LED05` | `BTN15` → `0x42 LED02` |
| **`ROW3`** | `BTN16` → `0x40 LED06` | `BTN17` → `0x40 LED07` | `BTN18` → `0x41 LED06` | `BTN19` → `0x41 LED07` | `BTN20` → `0x42 LED03` |
| **`ROW4`** | `BTN21` → `0x40 LED08` | `BTN22` → `0x40 LED09` | `BTN23` → `0x41 LED08` | `BTN24` → `0x41 LED09` | `BTN25` → `0x42 LED04` |
| **`ROW5`** | `BTN26` → `0x40 LED10` | `BTN27` → `0x40 LED11` | `BTN28` → `0x41 LED10` | `BTN29` → `0x41 LED11` | `BTN30` → `0x42 LED05` |
| **`ROW6`** | `BTN31` → `0x40 LED12` | `BTN32` → `0x40 LED13` | `BTN33` → `0x41 LED12` | `BTN34` → `0x41 LED13` | `BTN35` → `0x42 LED06` |
| **`ROW7`** | `BTN36` → `0x40 LED14` | `BTN37` → `0x40 LED15` | `BTN38` → `0x41 LED14` | `BTN39` → `0x41 LED15` | `BTN40` → `0x42 LED07` |

*Spare channels:* `0x42 LED08–LED15` (Global CH `40–47`) are not assigned to buttons, but remain testable via `leds on`, `chase`, `lamp`, and `led 0x42 <8-15> <0|1>`.

---

## Project Architecture

```text
UART_TEST/
├── platformio.ini                # Build targets: bluepill_f103c8 & bluepill_clone
├── include/
│   ├── Config.h                  # All pin definitions, I2C addresses, register masks & timings
│   ├── Console.h                 # Serial1 logging, I2C scanner, interactive test CLI
│   ├── DisplayController.h       # 16x2 HD44780 LCD wrapper
│   ├── KeypadController.h        # IS31IO7326 I2C key-scan driver & button state tracking
│   └── LedController.h           # 3x PCA9685PW multi-driver manager, mapping & animations
└── src/
    ├── main.cpp                  # Boot sequence (setup) & non-blocking main loop
    ├── Console.cpp
    ├── DisplayController.cpp
    ├── KeypadController.cpp
    └── LedController.cpp
```

### Runtime Behavior
1. **Startup (`setup()`):**
   - Configures `PC13` heartbeat LED and opens `Serial1` (`9600` baud) with a startup banner.
   - Initializes the 16x2 LCD (`DATA ENTRY TEST` / `LCD 16x2 READY`).
   - Starts `I2C1` (`PB6`/`PB7`) and automatically runs a full I2C bus scan (`0x01–0x7E`).
   - Probes and initializes all 3 `PCA9685PW` chips (`1000 Hz`) and the `IS31IO7326` (`CFG=0x15`).
   - Updates the LCD with an init summary (`KP:OK  PCA:3/3` / `PRESS ANY KEY...` or `CHECK SERIAL1!`).
   - Runs a non-blocking 2-flash Power-On Self-Test (POST) across all 48 LED channels.
2. **Main Loop (`loop()`):**
   - Polls `Serial1` for interactive CLI commands without blocking.
   - Polls `IS31IO7326` every `5 ms`; each press/release logs to `Serial1`, updates the LCD (`PRS/RLS BTNxx Rx Cy` + `0x4x LEDxx CH:xx`), and updates that button's LED (momentary by default, or toggle via `mode`).
   - Advances non-blocking LED blinks/chase animations and toggles `PC13` at 1 Hz.

---

## Interactive Serial Console Commands (`Serial1 @ 9600`)

Connect a USB-to-UART adapter to `PA9` (TX) / `PA10` (RX) at **9600 baud, 8N1**, and type commands followed by Enter:

| Command | Description |
| :--- | :--- |
| `help` | List all available commands |
| `scan` | Scan I2C bus (`0x01–0x7E`) and identify connected ICs |
| `status` | Display health of all 3 PCA9685s, IS31IO7326 config bits, LED mode, polarity & pressed count |
| `leds on` / `leds off` | Turn all 48 PCA9685 LED channels 100% ON or OFF |
| `led <0-47> <0\|1>` | Control a single global LED channel (`0–47`) |
| `led <0x40\|0x41\|0x42> <0-15> <0\|1>` | Control a specific chip and local channel (e.g., `led 0x41 4 1`) |
| `btn <1-40> <0\|1>` | Turn ON/OFF the mapped LED for `BTN1–BTN40` (e.g., `btn 17 1`) |
| `blink [N]` | Non-blocking blink of all 48 LEDs `N` times (default `2`) |
| `chase [ms]` | Toggle a walking 48-channel sweep across `0x40 → 0x41 → 0x42` (default `80 ms/step`) |
| `lamp` | Toggle Lamp Test (forces all 48 LEDs ON; restores previous states when turned off) |
| `invert` | Toggle PCA9685 PWM polarity (`NORMAL` Active HIGH vs `INVERTED` Active LOW) |
| `mode` | Toggle keypad LED action between `MOMENTARY` (lit while held) and `TOGGLE` |
| `kp reg` | Read and decode IS31IO7326 registers `0x08` (Config) and `0x10` (Key Status) |
| `kp raw` | Toggle verbose raw hex byte logging (`DN`, `KS`, `KM`, `PP`, `OD`) for every key event |
| `kp lp` | Toggle IS31IO7326 long-press repeat (`LE` bit in register `0x08`) |
| `lcd test` | Write `0123456789ABCDEF` / `LCD 16x2 TEST OK` to verify every LCD character cell |
| `lcd <text>` | Display custom text on LCD line 1 |
| `clear` | Clear terminal screen and reprint startup banner |

---

## Building & Uploading (PlatformIO)

Two PlatformIO environments are configured in `platformio.ini` (both upload via **ST-Link**):
- **`bluepill_f103c8`** — Genuine STM32F103C8T6 (`64 KB` Flash, SWD ID `0x1ba01477`)
- **`bluepill_clone`** — CKS CS32F103C8T6 clone (`128 KB` Flash, `CPUTAPID 0x2ba01477`)

```powershell
# Build both environments
pio run

# Build & upload to genuine Blue Pill
pio run -e bluepill_f103c8 -t upload

# Build & upload to clone Blue Pill
pio run -e bluepill_clone -t upload

# Open serial monitor (replace COMx with your USB-TTL port)
pio device monitor -p COMx -b 9600
```

---

## Bring-Up Troubleshooting Notes

- **LCD shows blank screen or solid blocks:** Adjust the contrast potentiometer on `J1` (`V0`), confirm `+5V` on `J2` Pin 2 (`VDD`), and verify `PA1` (`RW`) is connected cleanly. Send `lcd test` over `Serial1` to confirm writes.
- **LEDs stay ON when they should be OFF (or vice versa):** Button connectors supply `5PWR`/`5PWRD`. If your LEDs are wired common-anode (sunk by PCA9685 outputs), type `invert` in the serial console to test Active-LOW polarity live; if needed, change `LED_PWM_INVERT_DEFAULT` to `true` in `include/Config.h`.
- **Keypad presses don't match expected `R`/`C`:** Run `kp raw` in the serial console to inspect raw `PP` and `OD` indices directly from `IS31IO7326` register `0x10`. If rows and columns are swapped on a PCB revision, toggle `IS31IO7326_ROWS_ON_PP` in `include/Config.h`.
- **I2C devices missing:** Run `scan` on `Serial1` and verify `PB6` (SCL) / `PB7` (SDA) pull-up resistors (`4.7 kΩ`) and IC power rails.

---

## Doxygen API Documentation & Graphs

This repository includes a complete [Doxyfile](Doxyfile) and custom Graphviz architecture diagrams in [docs/architecture.dox](docs/architecture.dox).

- **Open generated HTML docs:** `docs/html/index.html` (see **Related Pages → Architecture & System Diagrams** for the hardware topology, key-to-LED dataflow, LED state machine, and runtime loop graphs, plus interactive SVG call/caller/include/class graphs on every module, class, and file page).
- **Regenerate docs** (requires Doxygen and Graphviz `dot` on `PATH`):

```powershell
doxygen Doxyfile
```
