# ADM_BatteryMonitor

Battery monitor project: STM32 firmware, KiCad hardware design, production files, documentation and test tools.

## Status

Work in progress. See the sub-folder READMEs for details.

## Repository layout

```
ADM_BatteryMonitor/
├── firmware/              app.c, main.c + README with flowchart
├── hardware/
│   ├── kicad/             BatteryMonitor.kicad_pro / .kicad_sch / .kicad_pcb (corrected design)
│   ├── datasheets/        empty, ready for datasheets
│   └── production/        Gerbers, drill files, BOM, placement file, PDFs
├── docs/                  system overview and firmware flowchart images + README
├── test/
│   ├── configurator/      BatteryMonitor_Configurator.html
│   ├── procedures/        accuracy and no-load test procedures
│   └── data/              calibration notebook, live-test and no-load photos
├── README.md              project overview, status, specs, quick start
└── .gitignore             ignores KiCad backups and STM32 build files
```

## Specs

TODO: add electrical and measurement specifications.

## Quick start

Open hardware/kicad/BatteryMonitor.kicad_pro in KiCad. Build and flash the firmware from firmware/ using the STM32 toolchain. Use test/configurator/BatteryMonitor_Configurator.html to configure the device, then run the procedures in test/procedures/ to verify accuracy and no-load current.
