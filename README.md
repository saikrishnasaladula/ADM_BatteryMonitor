# Intelligent Battery Monitor for Industrial AGVs

A standalone battery monitor for ADM Automation's iCart AGVs. It measures battery voltage and current in both directions, counts charge in and out, estimates **usable State of Charge (SoC)**, and reports everything to the vehicle controller over **isolated RS485 (Modbus RTU)**. Because it measures the battery from outside, it works with any off-the-shelf 24 V battery.

Masters Advanced Practice project, Northumbria University, for ADM Automation Ltd. Academic supervisor: Yuchao Liu.

## Status

| Item | Status |
| --- | --- |
| Hardware design (schematic and 4-layer PCB, Rev A) | Complete. Design-rule check 0 errors, 0 unrouted; schematic and PCB match. Final engineering review recommended before ordering. |
| Manufacturing files (Gerbers, drill, BOM, placement) | Generated, in `hardware/production/` |
| Firmware (STM32F103, C, STM32CubeIDE) | Working on the breadboard prototype (version 2.02) |
| PC configurator | Working, in `test/configurator/` |
| Bench testing (prototype, up to ~3 A) | Complete. Results in `test/results/summary.md` |
| PCB build and testing | Not yet started |

## Repository layout

```
ADM_BatteryMonitor/
├── firmware/        STM32CubeIDE project, source files and README
├── hardware/
│   ├── kicad/       KiCad project (version6.kicad_pro), custom shunt footprint
│   ├── datasheets/  Component datasheets
│   └── production/  Gerbers, drill files, BOM, placement file, PDFs
├── docs/            System overview and firmware flowchart
├── test/
│   ├── results/     Test summary and current-accuracy chart
│   ├── data/        Readings (CSV) and photos from every test session
│   ├── procedures/  Test and calibration procedures
│   ├── configurator/ PC set-up and monitoring tool
│   └── scripts/     Python Modbus logging script
└── README.md
```

## Key specifications

| Parameter | Value |
| --- | --- |
| Battery voltage | 18–32 V (24 V nominal) |
| Rated current | ±50 A continuous, 100 A for 10 s |
| Current sensing | 0.5 mΩ shunt (Littelfuse SSA5931) + INA240A1; ACS758 Hall sensor as alternative (jumper JP2) |
| ADC | ADS1115, 16-bit |
| Microcontroller | STM32F103C8T6 (prototype: STM32F103C6) |
| Communication | Isolated RS485 (ADM2587E), Modbus RTU, 115200 baud, 8E1 |
| Storage | FM24W256 FRAM (prototype: internal flash) |
| Board | 100 × 100 mm, 4 layers, 2 oz outer copper |

## Quick start

1. **Hardware:** open `hardware/kicad/version6.kicad_pro` in KiCad 9 or later.
2. **Firmware:** open the project in `firmware/` with STM32CubeIDE (File → Open Projects from File System), build, and flash with an ST-LINK.
3. **Set up and monitor:** open `test/configurator/BatteryMonitor_Configurator.html` in Chrome or Edge, connect a USB-RS485 adapter, and click Connect.
4. **Test:** follow `test/procedures/` (accuracy, no-load voltage, Modbus and calibration).
