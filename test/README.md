# Test

Bench testing of the Intelligent Battery Monitor, carried out on the breadboard prototype (STM32F103C6, ADS1115, ACS758 Hall sensor, MAX485 RS485 module, firmware 2.02).

| Folder | Contents |
| --- | --- |
| [`results/`](results/) | Summary of all results against the requirements, and the current-accuracy chart |
| [`data/`](data/) | Raw readings (CSV) and photos from every test session |
| [`procedures/`](procedures/) | Step-by-step test and calibration procedures |
| [`configurator/`](configurator/) | PC tool for set-up, calibration and live readings |
| [`scripts/`](scripts/) | Python script to read and log the monitor over Modbus |

## Test set-up

![Prototype on the test bench](data/test_setup_bench.jpg)

| Equipment | Use |
| --- | --- |
| Tenma 72-10505 programmable bench power supply | Acts as the battery (current-limited); current reference |
| Tenma 72-14630 bench multimeter | Voltage reference |
| 2 × 2.2 Ω, 50 W aluminium-clad resistors in series | Load |
| USB-RS485 adapter + PC with the configurator | Modbus master |
| ST-LINK V2 | Programming and debugging |

All tests were kept inside the safe 0–5 A window. Charging (+I) and discharging (−I) were tested by reversing the current through the sensor.

## Key results

| Test | Result |
| --- | --- |
| Current accuracy, 5–14 V, both directions | 20 of 20 readings within ±0.3 A; 17 of 20 within ±0.1 A |
| Voltage, no load, 21–23 V | Monitor within 0.04 V (0.2 %) of the supply display |
| Voltage under load | 0.05–0.33 V below the meter, mostly growing with current: likely a breadboard wiring drop (~0.1 Ω) |
| Measurement rate | 12.5 per second (requirement ≥ 10) |
| Modbus | 115200 baud, 8E1, readings refreshed twice a second |

Details in [`results/summary.md`](results/summary.md).
