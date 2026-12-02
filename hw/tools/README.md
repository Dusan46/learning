# hw/tools: Mac-side tools for the IMU stream

Receive, check and plot the Mega's 27-byte binary packets (see `pio/i2_imu_stream/include/packet.h`).

| File | Purpose |
|---|---|
| `packets.py` | Find, CRC-check and decode packets |
| `imu_rx.py` | Record the stream to CSV; count good, bad-CRC and missing packets |
| `imu_plot.py` | Timing, noise and tilt plots from a CSV |

## Setup (once)
```bash
cd hw
python3 -m venv .venv && source .venv/bin/activate
pip install pyserial numpy matplotlib
```

## Usage
Flash `pio/i2_imu_stream` first. Run from `hw/`, with the serial monitor closed.
```bash
source .venv/bin/activate
python tools/imu_rx.py --port /dev/cu.usbmodemXXXX --seconds 600 --out imu_rest.csv
python tools/imu_plot.py imu_rest.csv --rest 600
```