# Current and voltage accuracy test

**Requirements:** 7.2.1 (voltage ±1 %), 7.2.2 (current ±0.3 A, 0–5 A), 7.2.3 (zero offset ≤ 0.1 A)

**Equipment:** current-limited bench supply, 2 × 2.2 Ω 50 W load resistors, bench multimeter, USB-RS485 adapter, PC with the configurator.

1. Set the supply current limit to 5 A.
2. Connect supply → monitor current path → load. Connect the multimeter **at the monitor's voltage input** (not at the supply terminals), so wiring drops are not included.
3. Connect the monitor's RS485 port to the PC and open the configurator.
4. With no current flowing, click **Calibrate zero**. Record the current reading (zero offset).
5. Set the supply from 5 V to 14 V in 1 V steps. At each step record: supply current, meter voltage, monitor voltage and monitor current.
6. Reverse the current through the sensor and repeat step 5 for the other direction.
7. Record the results in the CSV format used in `data/02_calibration/`.

**Pass criteria:** current within ±0.3 A of the reference; zero offset ≤ 0.1 A; voltage within ±1 % (in the 18–32 V range).
