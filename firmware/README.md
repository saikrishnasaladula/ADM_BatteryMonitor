# Firmware: Intelligent Battery Monitor

STM32 firmware for the battery monitor. It measures battery voltage and current, counts charge in and out, estimates usable State of Charge (SoC), and acts as a Modbus RTU slave over RS485.

- **Version:** 2.02
- **Language:** C, STM32 HAL
- **Toolchain:** STM32CubeIDE, with STM32CubeMX for peripheral set-up
- **Prototype MCU:** STM32F103C6 (Blue Pill). PCB Rev A uses the STM32F103C8T6.

## What is in this folder

| Item | Contents |
| --- | --- |
| `Core/Src/` | Source files (`main.c`, `app.c`, interrupt and HAL set-up) |
| `Core/Inc/` | Header files (`main.h`, `app.h`, HAL configuration) |
| `Core/Startup/` | Start-up code for the STM32F103C6 |
| `Drivers/` | STM32 HAL and CMSIS libraries |
| `BatteryMonitor.ioc` | STM32CubeMX configuration (pins, clock, peripherals) |
| `STM32F103C6TX_FLASH.ld` | Linker script (memory layout) |
| `.project`, `.cproject`, `.mxproject` | STM32CubeIDE project files |
| `BatteryMonitor Debug.launch` | ST-LINK debug configuration |

Key source files:

| File | Purpose |
| --- | --- |
| `Core/Src/main.c` | Start-up: clock, GPIO, I²C1, USART1 and watchdog, then calls `App_Init()` once and `App_Loop()` forever |
| `Core/Src/app.c` | The application: measurement, charge counting, usable SoC, storage, Modbus RTU and diagnostics |
| `Core/Src/stm32f1xx_hal_msp.c` | Pin set-up for I²C1 (PB6/PB7) and USART1 (PA9/PA10) |
| `Core/Src/stm32f1xx_it.c` | Interrupt handlers (SysTick, USART1) |

## Pin map (prototype)

| Pin | Function |
| --- | --- |
| PA9 / PA10 | USART1 TX / RX to the RS485 transceiver |
| PA8 | RS485 driver enable (DE and RE) |
| PB6 / PB7 | I²C1 SCL / SDA to the ADS1115 ADC (address 0x48) |
| PB12–PB15 | Modbus address switches (ON = 0 V) |
| PC13 | Status LED |
| PA13 / PA14 | SWD debug (SWDIO / SWCLK) |

ADS1115 channels on the prototype: A0 = ACS758 current sensor, A1 = voltage divider (100 kΩ / 10 kΩ).

## Build and flash

1. Clone or download this repository.
2. In STM32CubeIDE: File → Open Projects from File System → select the `firmware` folder.
3. Project → Build Project.
4. Connect an ST-LINK V2 to the SWD pins (SWDIO, SWCLK, GND, 3.3 V) and click Run.

## How it works

![Firmware logic flow](../docs/firmware_flowchart.png)

- **Start-up:** load settings (defaults if invalid), check the address switches, configure the UART, restore the saved charge counters (or estimate SoC from resting voltage), start Modbus reception.
- **Main loop, repeated forever:** refresh the watchdog → answer any Modbus request → every 80 ms measure voltage and current, count charge and update SoC → every 1 s update the measurement rate → blink the status LED and re-read the address switches.
- **Self-calibration:** SoC is set to 100 % when the battery is held full and to 0 % when it is held at the empty voltage while discharging. Usable capacity is learned on each full-to-empty cycle.
- **Power-loss safety:** charge counters are saved to flash after a 1 % change (at most once a minute), every save interval (default 10 min), and at full or empty events.

## Modbus

- RS485, 115200 baud, 8E1 by default.
- Slave address from switches PB12–PB15 (1–15). With all switches off, the address saved in register 100 is used (default 1). All switches on at power-up restores the default serial settings.
- Function codes 03 and 04 (read), 06 and 16 (write).

| Registers | Contents |
| --- | --- |
| 0–27 | Measurements and status (read only): voltage, current, power, SoC, charge, health, runtime, flags |
| 100–125 | Settings (read/write): capacity, chemistry, thresholds, calibration, serial settings |
| 200 | Commands: 1 save, 2 zero current, 3 set full, 4 set empty, 5 reset Ah, 6 defaults, 7 restart, 8 reset health, 9 save counters |
| 201 | Set usable SoC (0.01 %) |

The full register map is in the project report, section 7.7.

## Set-up and calibration

Use `../test/configurator/BatteryMonitor_Configurator.html` (Chrome or Edge, USB-RS485 adapter):

1. Enter the battery chemistry, cells in series and capacity, or click "Fill typical values".
2. With no current flowing, click **Calibrate zero**.
3. Apply a known voltage, enter the multimeter reading and click **Calibrate voltage**.
4. Click **Save in monitor**.

## Known limitations

- Runs from the internal 8 MHz RC oscillator (about ±1 %), which affects charge-counting accuracy. Enable the external crystal for the PCB.
- Watchdog timeout is about 0.41 s.
- End of a Modbus frame is detected by UART idle line rather than the 3.5-character gap; fine for a single master.
- Receive buffer is 64 bytes, so one write is limited to 27 registers.

## Porting to the PCB (Rev A)

- ADC channels: AIN0 = voltage, AIN1 = current (INA240 or ACS758 via jumper JP2), AIN2 = temperature, AIN3 = 1.667 V reference. Measure current differentially (AIN1 − AIN3); INA240 path is 10 mV/A.
- Replace flash storage with the FM24W256 FRAM (I²C address 0x50).
- Enable the 8 MHz crystal (HSE).
