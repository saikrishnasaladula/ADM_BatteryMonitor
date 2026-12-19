# Test results summary

Prototype: STM32F103C6 + ADS1115 + ACS758-050B (Hall) + MAX485, firmware 2.02.
Reference instruments: Tenma 72-10505 bench supply (current, and voltage setting) and Tenma 72-14630 bench multimeter (voltage).

## 1. Current accuracy (calibration session, 5–14 V)

Data: [`../data/02_calibration/`](../data/02_calibration/)

![Current error against reference current](current_error_chart.png)

| Direction | Readings | Within ±0.3 A | Within ±0.1 A | Largest error |
| --- | --- | --- | --- | --- |
| Charging (+I) | 10 | 10 | 9 | +0.18 A at 13 V |
| Discharging (−I) | 10 | 10 | 8 | +0.27 A at 13 V |
| **Total** | **20** | **20** | **17** | |

Requirement 7.2.2 (±0.3 A, 0–5 A): conditions met on the prototype.

## 2. Voltage accuracy

| Session | Condition | Result | Data |
| --- | --- | --- | --- |
| No-load check | 21–23 V, 0 A | Monitor within **0.04 V (0.2 %)** of the supply display | [`04_no_load/`](../data/04_no_load/) |
| Live test | 6–10 V, 1.1–1.8 A | Monitor 0.08 V below the meter | [`03_live_test/`](../data/03_live_test/) |
| Calibration session | 5–14 V, 0.7–2.6 A | Monitor 0.05–0.33 V below the meter, mostly 0.13–0.25 V (about 2 % at 11–13 V) | [`02_calibration/`](../data/02_calibration/) |

Under load the difference generally grows with current, roughly 0.1 Ω (about 0.25 V at 2.5 A), although two points (5 V and 14 V discharging) do not follow the trend. This points to a wiring and ground drop on the breadboard between the meter and the monitor's input, not a scaling error. With no current flowing, inside the 18–32 V operating range, the reading is within 0.2 %.

Requirement 7.2.1 (±1 %, 18–32 V): met in the no-load check against the supply display. To be confirmed on the PCB with the meter connected at the monitor's input.

## 3. Before recalibration (session 1)

Data: [`../data/01_pre_calibration/`](../data/01_pre_calibration/)

Before the ACS758 settings were corrected for a 5 V sensor supply, the first table shows current about 0.17 A low at every point (a constant offset). The second table shows voltage 11.6–13.6 % high, and current 0.12–0.29 A low in one direction but within 0.05 A in the other (an offset combined with a sensitivity error). These readings led to the recalibration used in all later sessions.

## 4. Measurement and communication

| Item | Result | Requirement |
| --- | --- | --- |
| Measurement rate | 12.5 per second (80 ms schedule) | ≥ 10 per second (7.4.1) |
| Register refresh | Twice a second | ≥ 2 per second (7.4.2) |
| Modbus RTU | 115200 baud, 8E1, slave address set by switches or register | 7.5.1, 7.5.2 |


## Not yet tested

- Performance at the 50 A rating. By calculation: about 1.9 % worst-case current error, and a temperature rise of 19.8–27.0 °C once solder is added along the shunt and ACS758 areas and a 2.5 mm² copper wire along the ACS758 area (26.2–41.7 °C as bare copper). See the project report, section 8.4.
- Supply current from a 24 V battery (about 41 mA by calculation; needs the PCB)
- The full and empty SoC calibration
- Charge accumulation over a long profile, and power-loss recovery
- The 18–32 V supply range and isolation (the prototype RS485 module is not isolated)
