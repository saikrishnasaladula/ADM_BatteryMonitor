#!/usr/bin/env python3
"""
Read live values from the battery monitor over Modbus RTU and print or log them.

Usage:
    python modbus_read.py COM5                 # read once and print
    python modbus_read.py COM5 --log out.csv   # log twice a second until Ctrl+C
    python modbus_read.py /dev/ttyUSB0 --address 15 --log run.csv

Needs: pip install pyserial
Default serial settings match the monitor: 115200 baud, 8 data bits, even parity, 1 stop bit.
"""
import argparse, csv, struct, sys, time
import serial

def crc16(data: bytes) -> int:
    """Modbus RTU CRC-16 (polynomial 0xA001, initial value 0xFFFF)."""
    crc = 0xFFFF
    for b in data:
        crc ^= b
        for _ in range(8):
            crc = (crc >> 1) ^ 0xA001 if crc & 1 else crc >> 1
    return crc

def read_registers(port, address, start, count):
    """Function code 03: read holding registers. Returns a list of 16-bit values."""
    req = struct.pack(">BBHH", address, 3, start, count)
    req += struct.pack("<H", crc16(req))
    port.reset_input_buffer()
    port.write(req)
    expected = 5 + 2 * count
    resp = port.read(expected)
    if len(resp) < 5:
        raise IOError("no reply (check address, wiring and serial settings)")
    if resp[1] & 0x80:
        raise IOError(f"Modbus exception code {resp[2]}")
    if len(resp) != expected or crc16(resp[:-2]) != struct.unpack("<H", resp[-2:])[0]:
        raise IOError("damaged reply (CRC check failed)")
    return list(struct.unpack(f">{count}H", resp[3:3 + 2 * count]))

def u32(r, i): return (r[i] << 16) | r[i + 1]
def s32(r, i):
    v = u32(r, i)
    return v - (1 << 32) if v & 0x80000000 else v

def decode(r):
    """Convert registers 0-27 to engineering units (see register map, report section 7.7)."""
    return {
        "firmware": f"{r[0] >> 8}.{r[0] & 0xFF:02d}",
        "status_flags": f"0x{r[1]:04X}",
        "diag_flags": f"0x{r[2]:04X}",
        "voltage_V": r[3] / 1000,
        "current_A": s32(r, 4) / 1000,          # + = charging, - = discharging
        "power_W": s32(r, 6) / 1000,
        "usable_soc_pct": r[8] / 100,
        "remaining_Ah": u32(r, 9) / 1000,
        "ah_out": u32(r, 11) / 1000,
        "ah_in": u32(r, 13) / 1000,
        "health_pct": r[15] / 100,
        "learned_capacity_Ah": u32(r, 16) / 1000,
        "runtime_min": None if r[18] == 0xFFFF else r[18],
        "sensor_output_mV": r[19],
        "full_cycles": r[20] / 10,
        "full_charges": r[21],
        "uptime_s": u32(r, 22),
        "damaged_messages": r[24],
        "measurements_per_s": r[25],
        "address_switches": r[26],
        "slave_address": r[27],
    }

def main():
    ap = argparse.ArgumentParser(description="Read the battery monitor over Modbus RTU")
    ap.add_argument("port", help="serial port, e.g. COM5 or /dev/ttyUSB0")
    ap.add_argument("--address", type=int, default=1, help="Modbus slave address (default 1)")
    ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--log", help="CSV file to log to, twice a second, until Ctrl+C")
    a = ap.parse_args()

    port = serial.Serial(a.port, a.baud, bytesize=8, parity=serial.PARITY_EVEN,
                         stopbits=1, timeout=0.3)
    if not a.log:
        for k, v in decode(read_registers(port, a.address, 0, 28)).items():
            print(f"{k:22s} {v}")
        return

    with open(a.log, "w", newline="") as f:
        w = None
        print(f"Logging to {a.log}. Press Ctrl+C to stop.")
        try:
            while True:
                t = time.time()
                try:
                    d = {"time": time.strftime("%Y-%m-%d %H:%M:%S")}
                    d.update(decode(read_registers(port, a.address, 0, 28)))
                    if w is None:
                        w = csv.DictWriter(f, fieldnames=list(d)); w.writeheader()
                    w.writerow(d); f.flush()
                    print(f"{d['time']}  {d['voltage_V']:.3f} V  {d['current_A']:+.3f} A  "
                          f"SoC {d['usable_soc_pct']:.1f} %")
                except IOError as e:
                    print("read error:", e, file=sys.stderr)
                time.sleep(max(0, 0.5 - (time.time() - t)))
        except KeyboardInterrupt:
            print("Stopped.")

if __name__ == "__main__":
    main()
