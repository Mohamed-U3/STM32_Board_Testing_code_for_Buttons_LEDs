# FCS Gunner Console — STM32 Blue Pill Test Firmware (V2.1)

Modular PlatformIO (Arduino framework) bring-up and test firmware for the **Armored Fighting Vehicle Fire Control System (FCS) — Gunner Console** built around an **STM32F103C8T6 (Blue Pill)** MCU.

It tests and coordinates:
- **20 Direct GPIO Switches & Toggles** (Left Wing sight controls, Camera Focus, Battle Range, Lamp Test, Zoom/Thermal/LRF toggles, External Grip triggers) with automatic external pull-up / pull-down / floating diagnosis
- **5-Position Rotary Ammunition Selector** (`RW 1–RW 5`: Coaxial Gun, HEP, SABOT, HEAT, High Exposure) with automatic active-level detection and debouncing
- **3 × PCA9685PW** 16-channel PWM LED drivers (`0x40`, `0x41`, `0x42` — 48 channels total @ `1000 Hz`) with non-blocking blink and Lamp Test (BIT)
- **1 × TCA8418** 8×5 I2C key-scan matrix controller (`0x34`)
- **Optional 16x2 LCD** (`USE_PARALLEL_LCD` disabled by default because `PA1–PA7` are used by Gunner combat/toggle switches)
- **Interactive UART1 CLI** (`Serial1` on `PA9`/`PA10` @ `9600` baud) with ANSI color output

---

## Repository Branches

| Branch | Purpose |
| :--- | :--- |
| **`Gunner_test`** *(current)* | FCS Gunner Console V2.1 (`20 GPIO switches` + `5-pos rotary` + `3x PCA9685PW` + `TCA8418`) |
| **`Data_Entery_Test`** | Data Entry Panel test firmware (`16x2 LCD` + `3x PCA9685PW` + `1x IS31IO7326` @ `400 kHz` I2C) |
| **`master`** | Base branch synced with Gunner Console V2.1 |

---

## Hardware Pinout

### 1. Direct GPIO Pushbuttons & Toggle Switches (20 Inputs)

At startup (and on `diag`), `InputManager::diagnosePullResistors()` probes each pin with `INPUT_PULLUP` and `INPUT_PULLDOWN` to auto-detect whether it has an **external pull-up** (active LOW), **external pull-down** (active HIGH), or is **floating** (enables internal `INPUT_PULLUP`). Debounce time is `30 ms` (`BUTTON_DEBOUNCE_MS`).

| STM32 Pin | Label | Category | Function (`Config.h` Macro) | Hardware Notes |
| :---: | :---: | :--- | :--- | :--- |
| **`PB13`** | `BTN 1` | Left Wing | `CONTRAST_P` (`PIN_CONTRAST_P`) | Sight video contrast + |
| **`PB14`** | `BTN 2` | Left Wing | `CONTRAST_N` (`PIN_CONTRAST_N`) | Sight video contrast - |
| **`PB15`** | `BTN 3` | Left Wing | `BRIGHTNESS_P` (`PIN_BRIGHTNESS_P`) | Sight video brightness + |
| **`PA8`** | `BTN 4` | Left Wing | `BRIGHTNESS_N` (`PIN_BRIGHTNESS_N`) | Sight video brightness - |
| **`PA11`** | `BTN 5` | Left Wing | `EXPOSURE_P` (`PIN_EXPOSURE_P`) | Shares USB `D-` if USB CDC is active |
| **`PA12`** | `BTN 6` | Left Wing | `EXPOSURE_N` (`PIN_EXPOSURE_N`) | Shares USB `D+` if USB CDC is active |
| **`PA15`** | `BTN 7` | Left Wing | `COLOR` (`PIN_COLOR`) | JTAG `JTDI` — freed via `__HAL_AFIO_REMAP_SWJ_NOJTAG()` |
| **`PB3`** | `BTN 8` | Left Wing | `AUTO` (`PIN_AUTO`) | JTAG `JTDO` — freed via `__HAL_AFIO_REMAP_SWJ_NOJTAG()` |
| **`PB11`** | `BTN 9` | Camera Focus | `FOCUS_P` (`PIN_FOCUS_P`) | Camera focus + |
| **`PB10`** | `BTN 10` | Camera Focus | `AUTO_FOCUS` (`PIN_AUTO_FOCUS`) | Camera auto-focus |
| **`PB1`** | `BTN 11` | Camera Focus | `FOCUS_N` (`PIN_FOCUS_N`) | Camera focus - |
| **`PA6`** | `BTN 12` | General | `BATTLE_RANGE` (`PIN_BATTLE_RANGE`) | Combat battle range override |
| **`PA7`** | `BTN 13` | General | `LAMP_TEST` (`PIN_LAMP_TEST`) | Forces all 48 PCA9685 LEDs ON while held |
| **`PB0`** | `BTN 14` | Toggle 3 Zoom | `X3_ZOOM` (`PIN_ZOOM_X3`) | Sight zoom 3× |
| **`PA5`** | `BTN 15` | Toggle 2 Therm | `THERMAL_PIN` (`PIN_THERMAL`) | Thermal channel toggle |
| **`PA4`** | `BTN 16` | Toggle 1 LRF | `LRF_2ND_ECHO` (`PIN_LRF_2ND_ECHO`) | Laser rangefinder 2nd echo |
| **`PA3`** | `BTN 17` | Toggle 1 LRF | `LRF_OFF` (`PIN_LRF_OFF`) | Laser rangefinder OFF |
| **`PA2`** | `BTN 18` | Toggle 3 Zoom | `X16_ZOOM` (`PIN_ZOOM_X16`) | Sight zoom 16× |
| **`PA1`** | `SW_1IN` | External Grip | `Laser_fire_pin` (`PIN_LASER_FIRE`) | External grip laser fire trigger |
| **`PA0`** | `SW_2IN` | External Grip | `Encoder_pin` (`PIN_ENCODER_SW`) | External grip encoder switch |

---

### 2. 5-Position Rotary Ammunition Selector (`RW 1–RW 5`)

Debounce time is `35 ms` (`ROTARY_DEBOUNCE_MS`). Active level (`LOW` vs `HIGH`) is detected automatically in `InputManager::initRotarySwitch()` by checking the 1-of-5 majority idle level. Changing detents triggers a double feedback flash on the PCA9685 LEDs.

| Position | STM32 Pin | Label | Ammunition / Mode (`Config.h` Macro) | Hardware Notes |
| :---: | :---: | :---: | :--- | :--- |
| **1** | **`PB12`** | `RW 1` | `COAXIAL_GUN` (`PIN_ROTARY_COAX`) | Coaxial Machine Gun |
| **2** | **`PB4`** | `RW 2` | `HEP` (`PIN_ROTARY_HEP`) | JTAG `JNTRST` — freed via `__HAL_AFIO_REMAP_SWJ_NOJTAG()` |
| **3** | **`PB5`** | `RW 3` | `SABOT` (`PIN_ROTARY_SABOT`) | Armor-Piercing Fin-Stabilized Discarding Sabot |
| **4** | **`PB8`** | `RW 4` | `HEAT` (`PIN_ROTARY_HEAT`) | High-Explosive Anti-Tank |
| **5** | **`PB9`** | `RW 5` | `HIGH_EXPOSURE` (`PIN_ROTARY_HIGH_EXP`) | High Exposure Mode |

---

### 3. System, Debug, SWD & I2C Bus Pinout

| STM32 Pin | Function | Peripheral / Signal | Notes |
| :---: | :--- | :--- | :--- |
| **`PA9`** | `USART1_TX` | `Serial1` TX | Connect to USB-TTL adapter RX (`9600 8N1`) |
| **`PA10`** | `USART1_RX` | `Serial1` RX | Connect to USB-TTL adapter TX (`9600 8N1`) |
| **`PA13`** | `SWDIO` | ST-Link SWD | Kept active (`NOJTAG` keeps SWD enabled) |
| **`PA14`** | `SWCLK` | ST-Link SWD | Kept active (`NOJTAG` keeps SWD enabled) |
| **`PB6`** | `I2C1_SCL` | I2C Bus Clock | Standard Mode `100 kHz` (`Wire.begin()` default) |
| **`PB7`** | `I2C1_SDA` | I2C Bus Data | Shared by `3x PCA9685PW` & `TCA8418` |
| **`PC13`** | `LED_BUILTIN` | Heartbeat LED | Onboard Blue Pill LED (active `LOW`, 1 Hz toggle) |

---

### 4. I2C Peripheral Address Map (`I2C1`)

| 7-Bit I2C Address | Device | Role |
| :---: | :--- | :--- |
| **`0x34`** | `TCA8418` | 8×5 Matrix Keypad Controller (`KEYPAD_ROWS = 8`, `KEYPAD_COLS = 5`) |
| **`0x40`** | `PCA9685PW #1` | 16-Channel PWM LED Driver (`CH 00–15` @ `1000 Hz`) |
| **`0x41`** | `PCA9685PW #2` | 16-Channel PWM LED Driver (`CH 16–31` @ `1000 Hz`) |
| **`0x42`** | `PCA9685PW #3` | 16-Channel PWM LED Driver (`CH 32–47` @ `1000 Hz`) |
| **`0x70`** | `PCA9685 All-Call` | Default PCA9685 broadcast address (detected during `scan`) |
| **`0x27`** | `PCF8574` *(optional)* | Recognized by `scan` if an I2C LCD backpack is attached |

> **Parallel LCD Note (`USE_PARALLEL_LCD`):** `DisplayController` supports a 4-bit parallel 16x2 LCD on `PA1–PA7` (`RW=PA1`, `RS=PA2`, `EN=PA3`, `D4–D7=PA4–PA7`), but `USE_PARALLEL_LCD` is commented out in [Config.h](include/Config.h) by default because `PA1–PA7` are wired to the Gunner combat/toggle/grip switches.

---

## Project Architecture

```text
UART_TEST/
├── platformio.ini                # Build targets: bluepill_f103c8 & bluepill_clone
├── Doxyfile                      # Doxygen + Graphviz SVG documentation config
├── docs/
│   └── architecture.dox          # Custom Graphviz hardware, input & runtime diagrams
├── include/
│   ├── Config.h                  # Pinout, I2C addresses, debounce & color macros
│   ├── Console.h                 # Serial1 logger, I2C scanner, interactive CLI
│   ├── DisplayController.h       # Optional 16x2 parallel LCD controller (stubbed by default)
│   ├── InputManager.h            # 20 GPIO switches, 5-pos rotary selector & pull-resistor diagnostics
│   ├── KeypadController.h        # Adafruit TCA8418 8x5 matrix keypad driver
│   └── LedController.h           # 3x PCA9685PW manager, Lamp Test & non-blocking blinks
└── src/
    ├── main.cpp                  # Boot setup() sequence & non-blocking loop()
    ├── Console.cpp
    ├── DisplayController.cpp
    ├── InputManager.cpp
    ├── KeypadController.cpp
    └── LedController.cpp
```

### Runtime Behavior
1. **Startup (`setup()`):**
   - Initializes `PC13` heartbeat LED and opens `Serial1` (`9600` baud) with the FCS Gunner Console banner.
   - Starts `I2C1` (`PB6`/`PB7`).
   - Initializes `ledCtrl` (probes `0x40`, `0x41`, `0x42`), `inputMgr` (remaps JTAG pins `PA15`/`PB3`/`PB4` to GPIO, initializes 20 switches + 5-pos rotary), `keypadCtrl` (`TCA8418` @ `0x34`), and `displayCtrl`.
   - Runs `inputMgr.diagnosePullResistors()` and prints the complete GPIO pull-resistor & rotary ammo report.
   - Starts a non-blocking 2-flash Power-On Self-Test (`ledCtrl.startBlink(2, 100, 100)`).
2. **Main Loop (`loop()`):**
   - Services `Console::pollCommands()` (interactive `Serial1` CLI).
   - Polls `inputMgr.update()` (debounced switch presses/releases, `LAMP_TEST` override, and rotary ammo selection).
   - Polls `keypadCtrl.update()` (reads `TCA8418` FIFO events and maps `row * 5 + col` to PCA9685 LED channels).
   - Updates `ledCtrl.update()` (non-blocking blinks) and toggles `PC13` at 1 Hz.

---

## Interactive Serial Console Commands (`Serial1 @ 9600`)

| Command | Description |
| :--- | :--- |
| `help` | List all available CLI commands |
| `scan` | Scan I2C bus (`0x01–0x7E`) for `TCA8418`, `PCA9685` (`0x40–0x42`, `0x70`), and `PCF8574` (`0x27`) |
| `diag` | Re-run electrical pull-up / pull-down / floating diagnosis on all 20 switches & print rotary state |
| `leds on` | Turn all 48 PCA9685 LED channels ON (`4095`) |
| `leds off` | Turn all 48 PCA9685 LED channels OFF (`0`) |
| `blink [N]` | Non-blocking blink of all 48 LEDs `N` times (default `2`) |
| `lamp` | Toggle Lamp Test (BIT) mode (forces all 48 LEDs ON; restores saved levels on exit) |
| `status` | Show active ammunition selection, online PCA9685 count, TCA8418 status, and Lamp Test state |
| `clear` | Clear terminal screen and reprint startup banner |

---

## Building & Uploading (PlatformIO)

Two PlatformIO environments are configured in `platformio.ini` (both upload via **ST-Link**):
- **`bluepill_f103c8`** — Genuine STM32F103C8T6 (`64 KB` Flash, SWD ID `0x1ba01477`)
- **`bluepill_clone`** — CKS CS32F103C8T6 clone (`128 KB` Flash, `CPUTAPID 0x2ba01477`)

```powershell
# Build both environments
pio run

# Upload to genuine Blue Pill
pio run -e bluepill_f103c8 -t upload

# Upload to clone Blue Pill
pio run -e bluepill_clone -t upload

# Open serial monitor (replace COMx with your USB-TTL port)
pio device monitor -p COMx -b 9600
```

---

## Doxygen API Documentation & Graphs

This branch includes a complete [Doxyfile](Doxyfile) and custom Graphviz architecture diagrams in [docs/architecture.dox](docs/architecture.dox).

- **Open generated HTML docs:** `docs/html/index.html` (see **Related Pages → Architecture & System Diagrams** for the Gunner hardware topology, GPIO pull-diagnostic & debounce pipeline, TCA8418/PCA9685 dataflow, and boot/loop scheduler graphs, plus interactive SVG call/caller/include/class graphs on every module, class, and file page).
- **Regenerate docs** (requires Doxygen and Graphviz `dot` on `PATH`):

```powershell
doxygen Doxyfile
```
