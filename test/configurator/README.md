# PC configurator

`BatteryMonitor_Configurator.html` is a single web page that acts as the Modbus master for set-up, calibration and live monitoring.

1. Open it in **Chrome or Edge** (it uses the Web Serial API).
2. Connect a USB-RS485 adapter to the monitor.
3. Set the address (default 1) and serial settings (115200, 8E, 1 stop), then click **Connect**.

Features: live dashboard (usable charge, voltage, current, power, health, runtime), battery settings, zero/current/voltage calibration, communication settings, and a message log. **Try demo** shows the tool without hardware.
