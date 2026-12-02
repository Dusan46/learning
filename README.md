# Learning: C++ and embedded hardware

My learning repo alongside my PhD, as preparation for robotics software work.
The main project (a ROS 2 ground robot) will live in its own repository.

## Structure

- `cpp/`: exercises from [learncpp.com](https://www.learncpp.com), one folder per chapter.
- `hw/`: embedded C++ on an Arduino Mega 2560, written from datasheets
  rather than copied from kit examples.
  - `hw/arduino/`: Arduino IDE sketches, one per challenge (`c0_blinker` ... `c3_cli`)
  - `hw/pio/`: PlatformIO projects from C7 on (`c07_i2c_scan`, `i1_imu_lib`, `i2_imu_stream`)
  - `hw/tests/`: host-side C++ tests (CMake)
  - `hw/tools/`: Python tools on the Mac that receive, check and plot the board's data
  - `hw/plots/`: result plots
  - `hw/DEVLOG.md`: what I built each session, what broke, and how I verified it.

## Building

C++ exercises (CMake):

    cd cpp
    cmake -S . -B build -G Ninja
    cmake --build build

Arduino sketches: open the `.ino` file in the Arduino IDE, board
"Arduino Mega or Mega 2560". From challenge C7 on, sketches are PlatformIO
projects: `pio run -t upload` inside the project folder.

Python tools (from `hw/`, see `hw/tools/README.md`):

    python3 -m venv .venv && source .venv/bin/activate
    pip install pyserial numpy matplotlib

## Hardware: IMU at 100 Hz (M1, part 1)

MPU-6500 on an Arduino Mega, read by its registers at a fixed 100 Hz (Timer1),
sent to the Mac as 27-byte binary packets (sync bytes, sequence number,
timestamp, CRC-16) and decoded in Python.
Code: `hw/pio/i2_imu_stream/` (firmware), `hw/tools/` (Mac side).

Link: 10 min at 100 Hz, 59913 packets, 0 bad CRC, 0 missing.
Period 10.000 ms +/- 8 us, worst step 0.96 ms of 10 ms.

Noise at rest (filter 41 Hz, +/-4 g, +/-500 dps):

| | Measured std | Datasheet |
|---|---|---|
| Accelerometer | 3.1-3.5 mg | 1.9 mg |
| Gyro (10 min run) | 0.15-0.96 dps | 0.07 dps (excess is warm-up bias drift) |

Tilt: the gyro-only angle is smooth but drifts. The accel-only angle does not
drift but is noisy and jumps on a tap. A complementary filter (tau = 0.5 s)
uses the gyro for fast motion and the accel as the long-term reference.

![Roll: accelerometer, gyro and complementary filter](hw/plots/imu_tilt_cf_tau0.5.png)