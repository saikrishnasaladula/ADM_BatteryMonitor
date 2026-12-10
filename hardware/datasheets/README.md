# Datasheets

Datasheets for the main components on the Intelligent Battery Monitor PCB (Rev A). Reference designators match the schematic in `hardware/kicad`.

## Included in this folder

| File | Part | Ref | Role on the board | Source |
| --- | --- | --- | --- | --- |
| `STM32F103C8_datasheet.pdf` | STM32F103C8T6 | U5 | Microcontroller | [st.com](https://www.st.com/resource/en/datasheet/stm32f103c8.pdf) |
| `ADS1115_datasheet.pdf` | ADS1115 | U3 | 16-bit ADC (voltage, current, temperature) | [ti.com](https://www.ti.com/lit/ds/symlink/ads1115.pdf) |
| `INA240_datasheet.pdf` | INA240A1 | U7 | Current-sense amplifier for the 0.5 mΩ shunt | [ti.com](https://www.ti.com/lit/ds/symlink/ina240.pdf) |
| `ACS758_datasheet.pdf` | ACS758KCB-150B | U4 | Hall-effect current sensor (alternative path) | [allegromicro.com](https://www.allegromicro.com/-/media/files/datasheets/acs758-datasheet.pdf) |
| `TPS54360_datasheet.pdf` | TPS54360 | U1 | 18–32 V to 5 V buck converter | [ti.com](https://www.ti.com/lit/ds/symlink/tps54360.pdf) |
| `AMS1117_datasheet.pdf` | AMS1117-3.3 | U2 | 5 V to 3.3 V regulator | [advanced-monolithic.com](http://www.advanced-monolithic.com/pdf/ds1117.pdf) |
| `ZXMP10A17G_datasheet.pdf` | ZXMP10A17G | Q1 | Reverse-polarity protection MOSFET | [diodes.com](https://www.diodes.com/assets/Datasheets/ZXMP10A17G.pdf) |
| `B560C_datasheet.pdf` | B560C | D10 | Buck converter Schottky diode | [diodes.com](https://www.diodes.com/assets/Datasheets/ds13012.pdf) |
| `BAT54S_datasheet.pdf` | BAT54S | D4–D6 | ADC input clamp diodes | [diodes.com](https://www.diodes.com/assets/Datasheets/ds11005.pdf) |
| `SRR1260A_datasheet.pdf` | SRR1260A-470M | L1 | 47 µH buck inductor | [bourns.com](https://www.bourns.com/docs/Product-Datasheets/SRR1260A.pdf) |
| `ABM3_crystal_datasheet.pdf` | ABM3-8.000MHZ-D2Y | Y1 | 8 MHz crystal | [abracon.com](https://abracon.com/Resonators/abm3.pdf) |

## Not included: download from the manufacturer

| Part | Ref | Role on the board | Source |
| --- | --- | --- | --- |
| ADM2587E | U6 | Isolated RS485 transceiver | [analog.com](https://www.analog.com/media/en/technical-documentation/data-sheets/adm2582e-2587e.pdf) |
| FM24W256 | U8 | 32 KB I²C FRAM | [infineon.com](https://www.infineon.com/assets/row/public/documents/10/49/infineon-fm24w256-256-kbit-32k-x-8-serial-i2c-f-ram-datasheet-en.pdf)) |
| SM712 | D11 | RS485 surge protection | [semtech.com](https://www.semtech.com/products/circuit-protection/tvs-diodes/sm712) |
| SMCJ36CA | D1 | Input TVS diode | [littelfuse.com](https://www.alldatasheet.com/datasheet-pdf/view/59348/DIODES/SMCJ36CA.html) |
| BZT52H-C12 | D2 | 12 V Zener, MOSFET gate clamp | [(https://www.lcsc.com/datasheet/C7507961.pdf)]|
| 0.5 mΩ shunt | R25 | Current-sense shunt | [((https://www.littelfuse.com/assetdocs/littelfuse-current-shunt-resistor-ssa-datasheet?assetguid=70d56cd7-0fc3-4a62-93c9-7bee8cc82f45))] |
