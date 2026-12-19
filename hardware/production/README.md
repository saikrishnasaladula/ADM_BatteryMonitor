# Production files (Rev A)

Generated with KiCad 10 from the final board file (`version6_2.kicad_pcb`), after refilling all copper zones. The design passes the design rule check with 0 errors and 0 unconnected pads, and the schematic and PCB match.

| File | Use |
| --- | --- |
| `BatteryMonitor_gerbers_JLCPCB.zip` | Upload this to JLCPCB for the bare boards |
| `gerbers/` | The same Gerber and drill files, unzipped |
| `BatteryMonitor_BOM_JLCPCB.csv` | Parts list in JLCPCB format, for assembly |
| `BatteryMonitor_CPL_JLCPCB.csv` | Placement file in JLCPCB format, for assembly |
| `BatteryMonitor_BOM_full.csv` | Full parts list with part numbers, including parts fitted by hand |
| `BatteryMonitor_schematic.pdf` | Schematic |
| `BatteryMonitor_assembly_top.pdf` | Top-side drawing to help with assembly |

## Board settings for the JLCPCB order

| Setting | Value |
| --- | --- |
| Layers | 4 |
| Size | 100 × 100 mm |
| Thickness | 1.6 mm |
| Outer copper | 2 oz |
| Inner copper | 0.5 oz |
| Surface finish | HASL (lead-free) or ENIG |

## Parts fitted by hand

C12, D11, J4, J6–J9 (M4 terminals), R25 (shunt) and SW2 are not stocked by JLCPCB. They are listed as "Hand-fit" in `BatteryMonitor_BOM_full.csv`.

## Current path: required step after assembly

At 50 A two parts of the current path get too hot as bare copper. After assembly:

- add solder along the exposed copper next to the shunt (SH(1) area);
- add solder and a 2.5 mm² bare copper wire, soldered along its full length, on the exposed copper next to the ACS758 (ACS(2) area).

## Before ordering

1. Have the files checked by an experienced engineer.
2. In the JLCPCB part preview, check the rotation and polarity of every part, especially diodes, ICs and the electrolytic and tantalum capacitors.
