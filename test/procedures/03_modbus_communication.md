# Modbus communication test

**Requirements:** 7.4.2, 7.5.1, 7.5.2, FR10

1. Connect a USB-RS485 adapter (A to A, B to B, common to common). Fit the 120 Ω termination jumper if the monitor is at the end of the bus.
2. Run `python scripts/modbus_read.py COMx --address N` and check all values are read.
3. Run with `--log run.csv` for at least 30 minutes; check there are no read errors and that register 24 (damaged messages) stays at 0.
4. Change the address switches and confirm the monitor answers at the new address (register 27).
5. In the configurator, change a setting, click **Save in monitor**, power-cycle, and confirm the setting is kept.

**Pass criteria:** all registers read correctly at 115200 8E1; no damaged messages; settings survive a power cycle.
