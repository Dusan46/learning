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
    ap.add_argument("--tau", type=float, default=0.5)   
    args = ap.parse_args()

    d = np.genfromtxt(args.csv, delimiter=",", names=True)
    t = d["t_s"] - d["t_s"][0]

    dt = np.diff(t)
    print(f"period mean {dt.mean()*1e3:.3f} ms, min {dt.min()*1e3:.3f}, "
        f"max {dt.max()*1e3:.3f}; step time max {d['exec_us'].max():.0f} us")

    rest = t < args.rest
    for ax in ["ax_g", "ay_g", "az_g", "gx_dps", "gy_dps", "gz_dps"]:
        print(f"{ax:7s} mean {d[ax][rest].mean():+.4f}  std {d[ax][rest].std():.4f}")
    bias_x = d["gx_dps"][rest].mean()

    # Angle about z, two ways
    ang_acc = np.degrees(np.arctan2(d["ay_g"], -d["az_g"]))
    rate = -(d["gx_dps"] - bias_x)
    ang_gyro = np.concatenate([[0.0], np.cumsum(rate[1:] * dt)]) + ang_acc[0]

    # Complementary filter
    tau = args.tau
    ang_cf = np.empty_like(ang_acc)
    ang_cf[0] = ang_acc[0]
    for k in range(1, len(t)):
        alpha = tau / (tau + dt[k-1])
        ang_cf[k] = alpha * (ang_cf[k-1] + rate[k] * dt[k-1]) + (1 - alpha) * ang_acc[k]

    plt.plot(t, ang_acc, label="accelerometer only", alpha=0.6)
    plt.plot(t, ang_gyro, label="gyro only (bias removed)")
    plt.plot(t, ang_cf, label=f"complementary, tau={tau} s", linewidth=2)
    plt.xlabel("time [s]")
    plt.ylabel("angle about z [deg]")
    plt.legend()
    plt.grid(True)
    plt.savefig(args.csv.replace(".csv", f"_cf_tau{tau}.png"), dpi=120)
    plt.show()


if __name__ == "__main__":
    main()