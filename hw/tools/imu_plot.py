"""imu_plot.py - timing, noise and tilt from an imu_rx.py CSV.

Usage:  python tools/imu_plot.py imu.csv --rest 5
The first --rest seconds must be with the board lying still: they give the
gyro bias. Then tilt and tap the board.
Needs:  pip install numpy matplotlib
"""
import argparse

import matplotlib.pyplot as plt
import numpy as np


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("csv")
    ap.add_argument("--rest", type=float, default=5.0)
    args = ap.parse_args()

    d = np.genfromtxt(args.csv, delimiter=",", names=True)
    t = d["t_s"] - d["t_s"][0]

    # Timing: the board's own timestamps, so this is the real step period.
    dt = np.diff(t)
    print(f"period mean {dt.mean()*1e3:.3f} ms, min {dt.min()*1e3:.3f}, "
          f"max {dt.max()*1e3:.3f}; step time max {d['exec_us'].max():.0f} us")

    # Noise and bias from the resting part.
    rest = t < args.rest
    for ax in ["ax_g", "ay_g", "az_g", "gx_dps", "gy_dps", "gz_dps"]:
        print(f"{ax:7s} mean {d[ax][rest].mean():+.4f}  std {d[ax][rest].std():.4f}")
    bias_x = d["gx_dps"][rest].mean()

    # Roll two ways. Accelerometer: absolute but noisy, and wrong during taps.
    roll_acc = np.degrees(np.arctan2(d["ay_g"], d["az_g"]))
    # Gyro: smooth but drifts. Integrate with the real dt, not a constant.
    rate = d["gx_dps"] - bias_x
    roll_gyro = np.concatenate([[0.0], np.cumsum(rate[1:] * dt)]) + roll_acc[0]

    # YOUR CHANGE (I3): a complementary filter. Pick a time constant tau,
    # compute alpha = tau / (tau + dt) per sample, and blend:
    #   roll_cf[k] = alpha*(roll_cf[k-1] + rate[k]*dt) + (1-alpha)*roll_acc[k]

    plt.plot(t, roll_acc, label="accelerometer only", alpha=0.6)
    plt.plot(t, roll_gyro, label="gyro only (bias removed)")
    plt.xlabel("time [s]")
    plt.ylabel("roll [deg]")
    plt.legend()
    plt.grid(True)
    plt.savefig(args.csv.replace(".csv", "_roll.png"), dpi=120)
    plt.show()


if __name__ == "__main__":
    main()