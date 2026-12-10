# Production files (Rev A)

Generated from `hardware/kicad/BatteryMonitor.kicad_pcb` with KiCad.

| File | Use |
| --- | --- |
| `BatteryMonitor_gerbers_JLCPCB.zip` | Upload to JLCPCB for bare-board fabrication (4 layers, 1.6 mm, 2 oz outer copper) |
| `gerbers/` | The same Gerber and drill files, unzipped |
| `BatteryMonitor_BOM_JLCPCB.csv` | BOM in JLCPCB format, for SMT assembly |
| `BatteryMonitor_CPL_JLCPCB.csv` | Component placement (CPL) file in JLCPCB format |
| `BatteryMonitor_BOM_full.csv` | Full BOM with MPNs, including hand-fitted parts |
| `BatteryMonitor_schematic.pdf` | Schematic |
| `BatteryMonitor_assembly_top.pdf` | Top-side assembly drawing |

## Before ordering

1. Have the design reviewed by an experienced engineer.
2. In KiCad, refill all zones (press B) and re-run the design rule check, then regenerate these files.
3. In the JLCPCB part preview, check every part's rotation and polarity before confirming.

## Parts not assembled by JLCPCB

C12, D11, J4, J6–J9, R25 (shunt) and SW2 have no LCSC part number, so they are listed as hand-fit in `BatteryMonitor_BOM_full.csv`. Test points and mounting holes are not components.
