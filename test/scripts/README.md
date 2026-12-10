# Scripts

## modbus_read.py

Reads all live values (registers 0–27) from the monitor over Modbus RTU.

```
pip install pyserial
python modbus_read.py COM5                  # read once and print
python modbus_read.py COM5 --log run.csv    # log twice a second until Ctrl+C
python modbus_read.py COM5 --address 15     # monitor at address 15
```

Default serial settings: 115200 baud, 8 data bits, even parity, 1 stop bit.
