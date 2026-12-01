# CO3009 - Two-Road Traffic Light System (XNUCLEO-F103RB)

Course project for **Microprocessors - Microcontrollers (CO3009)**, Faculty of Computer Science and Engineering, HCMUT.  
Implements a deterministic two-road traffic light controller on the **STM32F103RBTx (XNUCLEO-F103RB)** with Grove Shield, driven by a custom O(1) cooperative time-triggered scheduler (`TIM2`, 10 ms tick) and hardware-independent Finite State Machines (FSMs).

## Group Members (Class CC01)

| No. | Full Name | Student ID | Branch | Main Responsibilities |
|---|---|---|---|---|
| 1 | Nguyễn Văn Hoàng Phát | 2352896 | `feature/integration` | CubeMX setup, O(1) scheduler, software timer, system integration & lab debugging |
| 2 | Nguyễn Cao Tiến | 2453245 | `feature/drivers` | Peripheral drivers (2-bit traffic light, button, DHT20 with CRC-8, I2C LCD) |
| 3 | Nguyễn Thành Phát | 2352894 | `feature/fsm` | Shared global state, Automatic / Manual / Tuning FSMs, safety validation & report |

## Hardware Connections

| Device | Grove / Board Pin | STM32 Pin | Mode | Label / Role |
|---|---|---|---|---|
| Traffic Light 1 (`ACLAB-SCH07`) | D3, D4 | `PB3`, `PB5` | Output PP | `TL1_A`, `TL1_B` (2-bit: `00=OFF, 01=AMBER, 10=GREEN, 11=RED`) |
| Traffic Light 2 (`ACLAB-SCH07`) | D5, D6 | `PB4`, `PB10` | Output PP | `TL2_A`, `TL2_B` (2-bit: `00=OFF, 01=AMBER, 10=GREEN, 11=RED`) |
| Button Module 1 | D7, D8 | `PA8`, `PA9` | Input Pull-up | `BTN_1` (`BTN_MODE`), `BTN_2` (`BTN_INC_SWITCH`) |
| Button Module 2 | D9, D10 | `PC7`, `PB6` | Input Pull-up | `BTN_3` (`BTN_DEC`), `BTN_4` (`BTN_CONFIRM`) |
| On-board USER Button | USER | `PC13` | Input NoPull | `BTN_USER` (cycle reset / restore default 5-3-2 in Tuning) |
| On-board LED (`LD2`) | D13 | `PA5` | Output PP | `LED_LD2` (2 s startup one-shot & 2 Hz tuning indicator) |
| DHT20 & 16x2 I2C LCD | Red I2C Slot | `PB8` (SCL), `PB9` (SDA) | I2C1 AF_OD (100 kHz) | DHT20: `0x38` (`0x70`), LCD: `0x21` (`0x42`) |
| ST-LINK Debug | SWD | `PA13`, `PA14` | Serial Wire | `SWDIO`, `SWCLK` (SWJ No-JTAG remap) |

## Repository Structure

```text
CO3009_TrafficLight_BTL_VXL_HK261/
├── CO3009_vxl/
│   ├── Core/
│   │   ├── Inc/   button.h, dht20.h, fsm_automatic.h, fsm_manual.h, fsm_tuning.h,
│   │   │          global.h, lcd.h, main.h, scheduler.h, software_timer.h,
│   │   │          stm32f1xx_hal_conf.h, stm32f1xx_it.h, traffic_light.h
│   │   └── Src/   button.c, dht20.c, fsm_automatic.c, fsm_manual.c, fsm_tuning.c,
│   │              global.c, lcd.c, main.c, scheduler.c, software_timer.c,
│   │              stm32f1xx_hal_msp.c, stm32f1xx_it.c, syscalls.c, sysmem.c,
│   │              system_stm32f1xx.c, traffic_light.c
│   ├── Drivers/   CMSIS and STM32F1xx_HAL_Driver
│   └── CO3009_TrafficLight1.ioc
├── .gitignore
└── README.md
```

## Build & Flash Instructions (STM32CubeIDE)

1. Clone the repository:
   ```bash
   git clone https://github.com/ken125678/CO3009_TrafficLight_BTL_VXL_HK261.git
   ```
2. Open **STM32CubeIDE** (using a workspace outside the cloned folder) and import via **File -> Import -> General -> Existing Projects into Workspace** pointing to `CO3009_vxl/` (leave *Copy projects into workspace* unchecked).
3. Verify in `CO3009_TrafficLight1.ioc` that **SYS -> Debug** is set to **Serial Wire** (SWD enabled).
4. Press **Ctrl + B** to build (`0 errors`).
5. Connect the XNUCLEO-F103RB board via USB and flash using **Run As -> STM32 C/C++ Application** (`Download verified successfully`).

## Operating Instructions

- **Startup:** `LD2` (`PA5`) lights up for 2 seconds then turns off automatically via `startup_led_oneshot`. The controller starts in **Automatic** mode (`R = 5 s, G = 3 s, A = 2 s`) displaying countdowns on LCD Row 0 and live DHT20 temperature/humidity on Row 1.
- **Automatic Mode:** Press `D7` (`BTN_MODE`) to switch to **Manual** (preserving the active Green lane). Press `PC13` (`USER`) to restart the cycle at `AUTO_RED1_GREEN2`.
- **Manual Mode:** Press `D8` (`BTN_INC_SWITCH`) to switch priority lane through a mandatory Amber clearance phase (inputs during Amber are ignored). Press `D7` to enter **Tuning**, or `PC13` to return to **Automatic**.
- **Timing Adjustment (Tuning) Mode:** `LD2` blinks at 2 Hz and both traffic modules display the color currently being tuned.
  - `D7`: Cycle `TUNE_RED` -> `TUNE_GREEN` -> `TUNE_AMBER` -> Exit to Automatic (discards unsaved edits).
  - `D8` / `D9`: Increment / decrement by 1 s (tap or hold 1 s for 250 ms auto-repeat), enforcing `Red = Green + Amber` within `[1, 99]`.
  - `D10`: Validate, commit new durations, and restart Automatic mode.
  - `PC13`: Reset draft durations to `5 / 3 / 2` without leaving Tuning.

## Demo Video

- Hardware demonstration: [Google Drive Video](https://drive.google.com/file/d/1lNiWjcs3zttZ5rsB3OvWddPHJpQWJeMx/view?usp=sharing)