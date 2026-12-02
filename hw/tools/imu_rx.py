"""imu_rx.py - record the IMU stream to CSV and count good/bad/missing packets.

Usage:  python tools/imu_rx.py --port /dev/cu.usbmodem14101 --seconds 600
Needs:  pip install pyserial
"""
import argparse
import csv
import time

import serial

from packets import PacketReader, TimeUnwrapper, SIZE

ACC_LSB_PER_G = 8192.0    # +/-4 g range (ACCEL_CONFIG AFS_SEL = 1)
GYR_LSB_PER_DPS = 65.5    # +/-500 deg/s range (GYRO_CONFIG FS_SEL = 1)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", required=True)
    ap.add_argument("--seconds", type=float, default=60)
    ap.add_argument("--out", default="imu.csv")
    args = ap.parse_args()

    ser = serial.Serial(args.port, 115200, timeout=0.1)
    time.sleep(2.5)  # opening the port resets the Mega; wait for it to boot
    ser.reset_input_buffer()

    reader = PacketReader()
    clock = TimeUnwrapper()
    t_end = time.time() + args.seconds
    t_print = time.time() + 1

    with open(args.out, "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["t_s", "seq", "ax_g", "ay_g", "az_g",
                    "gx_dps", "gy_dps", "gz_dps", "exec_us", "errors"])
        while time.time() < t_end:
            for ptype, seq, t_us, d in reader.feed(ser.read(SIZE * 10)):
                if ptype != 1:
                    continue
                w.writerow([f"{clock.seconds(t_us):.6f}", seq,
                            d[0] / ACC_LSB_PER_G, d[1] / ACC_LSB_PER_G,
                            d[2] / ACC_LSB_PER_G,
                            d[3] / GYR_LSB_PER_DPS, d[4] / GYR_LSB_PER_DPS,
                            d[5] / GYR_LSB_PER_DPS, d[6], d[7]])
            if time.time() > t_print:
                t_print += 1
                print(f"good {reader.good:6d}   bad CRC {reader.bad:3d}   "
                      f"missing {reader.missing:3d}")
    print(f"Done: {reader.good} packets in {args.out}")


if __name__ == "__main__":
    main()