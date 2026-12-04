# Hardware dev log

Phase 1 hardware hour, weeks 2–5: one challenge (C1–C12) at a time from
`Phase1_Hardware_Workbook_Weeks2-5.pdf`, written from datasheets instead of
following the ELEGOO lessons (did lessons 1–24 first; too passive).

Entry format: Spec said - Broke - Verified - Learned - Next.
"Broke" is symptom -> cause. "Verified" always has a number.

---

## 2026-10-31 - Exercise 0 - Blinker class
- **Spec:** two LEDs at independent rates, `millis()` only, no `delay()`.
- **Broke:**
  - Both LEDs stuck on -> `on_ = ~on_`: bitwise NOT on a bool gives -1 / -2,
    both convert to `true`. Fix: `!on_`.
  - Both LEDs "on" (actually toggling every loop, dimmer) ->
    `last_toggle_ms_` stored the period instead of `now_ms`, so
    `now - last` stayed >= period forever. Found by tracing values by hand.
- **Verified:** 500 ms and 100 ms half periods visibly independent.
- **Learned:** class/object, public/private, constructor + initializer list,
  `begin()` vs constructor, `const` getters. Rollover-safe timing:
  `now - last >= interval`. `= now` (drifts) vs `+= period` (keeps schedule).

## 2026-10-31 - C1 - Debounced Button class
- **Spec:** Ganssle part 1: bounce lasts ~ms. Internal pull-up: released = HIGH,
    pressed = LOW. Wait-for-stable debouncer, not lockout (lockout accepts noise 
    spikes).
- **Broke:**
  - First `update()` wrote the raw pin into `stable_pressed_` and never
    updated `last_raw_` -> no debouncing. Fix: raw in a local variable,
    one job per member.
  - `pinMode(OUTPUT)` / `INPUT` instead of `INPUT_PULLUP` -> floating input
    (OUTPUT could short the pin if driven HIGH).
  - `counter` declared inside `setup()` -> out of scope in `loop()`.
- **Verified:** 50 presses -> 50 counts at 20 ms; 54 counts at 0 ms.
- **Learned:** edge = change of the *decided* state; edge flags cleared at
  the start of `update()` so every reader in one loop pass sees them;
  counting/printing belongs in the application, not in `Button`.
- **Next:** C2a scheduler.

## 2026-11-01 - C2a - Task scheduler

**Spec:** Run 3 LEDs (2, 5, 11.1 Hz), a 1 s heartbeat and the C1 button
without delay(). One Task struct {last, period, action}, one table, one
loop over the table. Button polled on every loop() pass.

**Broke:**
- Timing block copied into every class (Blinker, SerialP) -> same logic
  three times. Fix: data per task in a struct, logic once in loop().
- SerialP::begin() declared but not defined -> linker: "undefined reference".
  Member typo last_period_ms_ -> compiler: "not declared". Linker errors
  name a function, not a line.
- Blinker.isOn(): called on the class, not an object.
- One switchLight() for three rows: an Action has no parameters, so it
  can't know which row called it -> one function per LED.
- Writing !slow.isOn() without updating on_ -> LED stuck on.
  Fix: Blinker::toggle() keeps its own state.
- `void` in the action slot: a type, not a function.
- tasks[0].update(): a struct has no functions; the loop does the work.
- last = now -> drift: lateness accumulates. Fix: last += period.
- Serial.begin twice: Serial is shared, so it belongs in setup().

**Verified:**
- 50 presses -> 50 counts while all LEDs blink.
- LED rates and heartbeat: by eye only.

**Learned:**
- struct = data, class = data + behaviour.
- A function pointer stores *which* function to call, as data.
- for (Task& t : tasks) visits each row; & = the real row, not a copy.
- .h holds the class, .cpp the member functions; only the .ino gets
  Arduino.h automatically.

## 2026-11-01 - C2b - Timer1 compare-match interrupt (1 s blink)

**Spec:** Blink LED_BUILTIN from a Timer1 interrupt with an empty loop():
first Normal mode (overflow), then exactly 1 s in CTC mode. Registers by
hand from the ATmega2560 datasheet, chapter "16-bit Timer/Counter": Waveform
Generation Mode table, Clock Select table, TCCR1A/TCCR1B/TIMSK1 register
descriptions, vector table in the Interrupts chapter. No TimerOne library.
- Why not millis(): Timer0 overflows every 1.024 ms; millis() adds 1 per
  overflow and jumps by 2 about every 42 overflows to catch up. A
  millis()-scheduled "10 ms" task really runs every 10 or 11 ms.
- rate = 16 MHz / prescaler / (ceiling + 1)
- Normal, /256: 62 500 counts/s, overflow every 65 536 -> 1.049 s. No
  prescaler gives exactly 1 s: the ceiling is fixed at 65535.
- CTC, /256, OCR1A = 62499: counts 0..62499 = 62 500 counts = 1.000 s.
  Ceiling is N - 1 because 0 is counted too.
- Final: TCCR1A = 0; TCCR1B = WGM12 | CS12; OCR1A = 62499;
  TIMSK1 = OCIE1A; ISR(TIMER1_COMPA_vect).

**Broke:**
- Lost in the datasheet -> read it register by register with no idea what
  mattered. Fix: start from what I want (mode, speed, event) and look up
  only those fields. 7 bits out of ~30 mattered.
- Thought COM1A1 (TCCR1A bit 7) enables the comparison -> it only chooses
  what pin OC1A (D11) does on a match. The compare always runs; the
  interrupt is enabled in TIMSK1.
- `TCCR1B = (1 << WGM12);` then `TCCR1B = (1 << CS12);` -> second `=`
  replaced the whole byte, WGM12 gone, back in Normal mode. Fix: `|=`.
- 62499 written into TCNT1 -> that's the counter, so it only set the
  starting point. The ceiling lives in OCR1A.
- Kept TOIE1 / TIMER1_OVF_vect in CTC -> counter resets at OCR1A, never
  reaches 65535, overflow never fires. Fix: OCIE1A + TIMER1_COMPA_vect.
- The broken version would still have blinked at ~1.049 s (first overflow
  after 3037 counts, then every 65 536). 5 % is invisible by eye -> measure.

**Verified:**
- ISR sets a volatile flag; loop() prints millis() when it sees it.
- 25 readings 999 -> 24999: 24 intervals, 24 000 ms = 1000 ms average.
- Single intervals 999-1001 ms (14999 -> 16000 -> 16999): millis()
  granularity (lags 0 to ~1 ms, jumps by 2 to catch up), not Timer1.
  The wobble is in the ruler, not in what's measured.
- Both timers run from the same 16 MHz clock: this checks the
  configuration, not the crystal.

**Learned:**
```
16 MHz -> prescaler (CS) -> TCNT1 counts 0, 1, 2 ... ceiling -> back to 0
                                                        |
                                    flag -> if enabled in TIMSK1 -> ISR
```
- Three decisions: how fast (CS bits; CS = 000 = stopped, setting CS
  starts it), where the ceiling is (WGM: Normal = 65535, CTC = OCR1A),
  which event calls my code (TIMSK1 bit + matching vector name).
- Configure once in setup(); the ISR runs whatever loop() does.
- ISR can fire between any two instructions: keep it tiny, no Serial.
- volatile: shared with an ISR; the compiler must not keep a stale copy.
- TCCR1A / TCCR1B = control byte 1 and 2; the A/B is NOT channel A.
  TCCR1A: COM (pins) + WGM11..10. TCCR1B: input capture + WGM13..12 + CS.
  WGM is split: take 4 bits from the mode table, put each where it lives.
- Bit names are positions: CS12 = 2, (1 << CS12) = 0b00000100.
  `|` combines bits, `=` replaces the register, `|=` adds to it.
- First write with `=`: the Arduino core set Timer1 up for PWM before
  setup(). Start the clock (CS) last.
- avr-libc only gives names (TCCR1B = 0x81, CS12 = 2, ISR() macro).

**Next:** C2 = C2a scheduler + C2b timer.

## 2026-11-01 - C2 - Scheduler + Timer1 tick (C2a + C2b combined)

**Spec:** Keep the C2a task table (LEDs, heartbeat, button on millis()) and
add a second lane driven by Timer1: CTC, /64, OCR1A = 249 -> 1 kHz tick.
ISR: g_ticks++ (never reset, a precise ms counter) and a sub-counter that
sets a flag every 10th tick. loop() clears the flag and runs the 100 Hz
step. Workbook done-when: 10.00 ms period, jitter, step execution time.
- 16 MHz / 64 = 250 000 counts/s; 250 counts per tick -> ceiling 249.
- Two lanes in loop(): soft timing (millis) for LEDs/heartbeat/button,
  hard timing (Timer1) for the future PI loop.

**Broke:**
- OCR1A = 25000 -> 10 Hz, not 1 kHz, and ignored ceiling = N - 1.
- Reset g_ticks every 10 ticks -> it stopped being a ms count. Fix: two
  counters, g_ticks (never reset) + static uint8_t sub (0..9).
- Flag never cleared -> after the first 10 ms the lane-2 block ran on every
  loop() pass, printing a flood of 0s and 1s. Fix: clear it first thing.
- Read g_ticks twice (print, then prev = g_ticks) -> two different values
  possible. Fix: one atomic read into a local, use only the local.

**Verified:**
- Lane 2 prints ticks per step: 10 on every line.
- Period, jitter, step time: NOT MEASURED YET (see Next).

**Learned:**
- Torn read: g_ticks is 4 bytes and the AVR loads one byte at a time, so
  the ISR can fire between loads. At 255 -> 256 (0x000000FF -> 0x00000100)
  loop() can assemble 0x000001FF = 511: half old, half new value.
- It's rare (needs the ISR in that window and a carry into the next byte),
  so testing almost never shows it. That's what makes it dangerous.
- ATOMIC_BLOCK(ATOMIC_RESTORESTATE) = interrupts off, copy, restore. No tick
  is lost: a pending interrupt runs right after.
- Only multi-byte variables shared with an ISR need this. A bool is one
  byte and can't tear. Variables shared only between loop() functions need
  neither volatile nor atomic.
- static local: initialised once, keeps its value between calls; a global
  only that function can see.
- A 1 ms tick is a general timebase: other rates can be derived from it.

**Next:**
- C2 measurement when the logic analyzer arrives: capture pin 9, period,
  jitter (min/max), high time. If it hasn't arrived by C10, use the
  micros() version instead.

  ## 2026-11-02 - C3a - line reader

**Spec:** Read serial input without blocking. LineReader collects chars
into a 32-byte buffer; '\r' or '\n' ends a line; too long -> ERR overflow;
empty lines ignored. Decisions: led n off/on holds until rate; rate in
half periods, 10..10000 ms; execute() checks n; lower case only, extra
spaces OK; empty lines ignored.

**Broke:**
- Lane 2 printed 100 lines/s -> moved tick count into the heartbeat,
  lane 2 now only runs controlStep().
- Both NL & CR gave an extra empty line -> ignore empty lines.

**Verified:**
- Heartbeat: 1000
- Echo correct with Newline, CR, Both; nothing with No line ending
  until a line end arrives.
- 40-char line -> ERR overflow, next line correct.
- Button: 10 presses -> 10 counts during typing.

**Learned:**
- NL = '\n' (10), CR = '\r' (13); terminals disagree on which they send.
- A C string ends with '\0'; 32-byte buffer = 31 chars + terminator.
- Reset at the start of the next feed(), so the line stays readable.

**Next:** parser (parse(const char*) -> Command), then execute().

## 2026-11-03 - C3b - parser, first draft

**Spec:** parse(const char*) -> Command with no Arduino calls, so it
can be unit-tested on the Mac. Tokens with strtok, commands with
strcmp, numbers with strtol + end pointer check.

**Done:**
- parse() stub wired into lane 3: ERR <reason> or OK.
- First full parse(): led, rate, status, help, with error reasons.

**Broke (known, not fixed yet):**
- help/status read an LED index -> "help" gives ERR missing argument.
- "too many arguments" only checked for help/status -> "led 1 on x" accepted.
- cli_parser.cpp needs its own <string.h> and <stdlib.h>.

**Learned:**
- enum class: names stay scoped (CmdType::Led), no silent int conversion.
- A function returning a struct: store it, then read its fields.
- strtok writes into the string, so parse a copy; strcmp == 0 means equal.

**Next:** restructure (help/status first, extra-args check at the end),
makeError() helper, Command cmd{}; then the test table.

## 2026-11-06 - C3c - parser fixed, Mac tests

**Spec:** parse() unit-tested on the Mac with GoogleTest; same .cpp
compiled for the Mega and for the Mac.

**Broke:**
- help/status read an LED index -> moved them before the index read.
- Extra-args check only in led/rate -> "status 3" accepted. One check
  at the end now.
- "rate 1": strtol(nullptr) -> would segfault on the Mac.
- ms max 100000 in a uint16_t (max 65535) -> 70000 wrapped to 4464.

**Verified:** ctest 11/11 passed.

**Learned:**
- Unit test: fixed input -> parse() -> check fields; GoogleTest gives
  TEST, EXPECT_EQ, EXPECT_STREQ and main().
- EXPECT_STREQ for C strings: EXPECT_EQ would compare pointers.

**Next:** PlatformIO + C7.

## 2026-11-08 - PlatformIO setup + (C7) I2C scanner

### PlatformIO
**Spec:** New PIO project hw/pio/c07_i2c_scan, env [mega], monitor_speed
115200, build_src_flags = -Wall -Wextra [-Wshadow]. Blink + banner, non-blocking.

**Broke:**
- `pio: command not found` -> PIO Core lives in ~/.platformio/penv/bin;
  added it to PATH in ~/.zshrc. VS Code terminal only picked it up after
  quitting VS Code with "quit" (terminals inherit PATH at app start).
- `NotPlatformIOProjectError` -> ran pio one folder too high; pio must run
  in the folder that contains platformio.ini.
- Upload: `stk500v2_getsync(): timeout`, then monitor: `Could not exclusively
  lock port` -> a pio device monitor was still running in another terminal.
  Only one program can own the serial port at a time. 

**Verified:** build 193 B RAM / 2626 B flash; upload verified by avrdude;
banner visible in the monitor at 115200.

**Learned:**
- pio run = build (avr-gcc -> firmware.elf -> firmware.hex in .pio/build/);
  -t = --target: upload (avrdude), clean, monitor, compiledb; -v shows the
  real compiler command lines.
- build_flags also hits the Arduino core; build_src_flags only my src/.
- .cpp needs #include <Arduino.h> and forward declarations; the IDE hid both.

### C7 - I2C scanner
**Spec:** Probe 0x08..0x77 with beginTransmission + endTransmission,
print found addresses, count every return code and print the counts in words.
Wire.setWireTimeout(3000, true) after Wire.begin().

**Decisions:**
- Print one line per found address + one summary line per code that occurred.
- Scan once at boot; reset button rescans.
- On codes 4/5: keep going and count. A stuck bus = 112 × 3 ms \approx 0.34 s,
  and "every address failed" is itself the diagnosis.
- NACK (2) is the normal answer at an empty address, not an error.

**Broke:**
- Missing #include <Wire.h> -> Wire undefined.
- wireErrorText first printed the code as hex -> its job is only code -> text
  (returns const __FlashStringHelper*), the caller prints.
- `if (v == F("OK"))` never true -> compares pointers, not text. Logic uses
  the number (code == 0), text is only for us humans.
- if without braces + else -> "else without previous if". Braces always.
- Local `uint16_t counts` shadowed the global array -> "invalid types for
  array subscript". Fixed by moving the array into scanBus() (fresh zeros
  every scan).
- printHex2 grew an " ACK" -> one function, one job; counts print in decimal.

**Verified:**
- Empty bus: NACK 112, nothing else.
- GY-521 alone: 0x68 ACK, NACK 111 -> MPU-6050 family, AD0 low.
  (WHO_AM_I on Monday confirms the exact chip.)

**Learned (theory, SLVA704):**
- Open-drain: devices only pull low; pull-ups pull high. R*C sets the rise
  time: R too big -> slow edges, R too small -> too much sink current (3 mA).
- The receiver of a byte drives the ACK. Address byte: always the slave.
  In a read the master ACKs each byte and NACKs the last one on purpose.
- Repeated start: START without a STOP before it. Keeps the bus for the
  write-register-pointer-then-read sequence (endTransmission(false)).
- Standard 100 kHz (t_r <=> 1000 ns), Fast 400 kHz (<=> 300 ns), Fast+ 1 MHz.
- beginTransmission() and write() send nothing; the whole transaction
  happens in endTransmission(), which is why it returns the code.

**Not done (optional):**
- Step C: SDA held low, with/without timeout -> will be done on Tuesday in C9b.
- Step D: DS1307 on the same bus, address conflict (C8 is off the schedule).
- Later (analyzer): ACK/NACK capture labelled START/addr/R/W/ACK/STOP.

**Next:**  C9a writeReg/readRegs with repeated start,
WHO_AM_I (reg 117 / 0x75), wake via PWR_MGMT_1 (reg 107 / 0x6B), raw burst read.

### D0 · Nov 26 · inventory
All parts present.

Motor x2: JGB37-520 hall encoder, 12 V, 178 rpm no-load
- Gear ratio: 1:56 (assumed from rpm, confirm in M2)
- Encoder: 11 PPR, 5 V
- Counts/output rev: 11 × 4 × 56 = 2464
- Wires: red/white motor +/−, yellow/green enc A/B, blue/black enc 5 V/GND
- Stall current: ? (M0)

Driver: Cytron MDD10A, 5–30 V, 10 A cont. per channel, PWM + DIR
Adapter: 12 V, 5 A
IMU: GY-521, MPU-6050 at 0x68

Phase 2 order: deferred to ~Dec 14–20 (not needed before Jan 4).

### 2026-11-27 · I1 · IMU by registers
Spec said:

WHO_AM_I (0x75): 0x68 = MPU-6050, 0x70 = MPU-6500 (RM-MPU-6500A)
PWR_MGMT_1 (0x6B) resets to 0x01 on the 6500 (awake), 0x40 on the 6050 (asleep); code writes 0x01
ACCEL_CONFIG (0x1C) bits [4:3] = 1 -> +/-4 g, value 0x08
+/-4 g = 8192 LSB/g (PS-MPU-6500A, table 3.2)
Data at 0x3B: ax, ay, az, temp, gx, gy, gz, 14 bytes, high byte first
Gyro ZRO tolerance: +/-5 deg/s

Broke:

"MPU-6050 not found" -> the chip is an MPU-6500 (WHO_AM_I 0x70). Adafruit's library only accepts 0x68. 
The address 0x68 from C7 is the bus address, not the chip ID. Fix: read the registers directly, without the library.

Verified:

|a| = 1.003–1.004 g (spec 1.00 +/- 0.05) 
Gyro offsets, flat: x 0.66, y 0.64, z 0.21 deg/s (inside +/=5) 
Temperature: 27.8 deg C
14-byte read: 1740 us at 100 kHz, 590 us at 400 kHz

Next: I2, 100 Hz binary packets (Sat Nov 28). Use 400 kHz.

### 2026-11-28 · I2 · IMU at 100 Hz, binary packets · session 1/2 (steps 1–3)

**Status:** Listing 2 (packet.h) and Listing 3 (main.cpp),
together with Primer B. Steps 4–6 (datasheet drill, step timing, CRC check) next session.

**Packet layout: why 27 bytes**

| Field   | Bytes | Purpose |
|---------|-------|---------|
| sync    | 2     | 0xAA 0x55, marks the start of a packet |
| type    | 1     | 1 = IMU, 2 = motor |
| seq     | 2     | packet counter; a gap on the Mac = lost packets |
| t_us    | 4     | micros() at the start of the step (when the sample was taken) |
| data    | 16    | 8 × int16 (ax, ay, az, gx, gy, gz, step time, errors) |
| crc     | 2     | CRC-16/CCITT-FALSE checksum over type..data |
| total   | 27    | enforced by static_assert(sizeof(Packet) == 27) |

**Why 0xAA 0x55 can't appear in the board's text output**
ASCII is a 7-bit code (0–127). 0xAA = 170 is outside it, so text can never contain it.
0x55 = 85 is 'U' and can appear on its own. The receiver only accepts it right after
0xAA, so text can't fake a packet start.

**Why the CRC covers bytes 2–24 only**
The sync bytes are the same in every packet and only mark the start. The CRC can't
include its own field. So it covers 27 − 4 = 23 bytes.

**Clarified today**
- CRC: a checksum on the data. The Mega computes it before sending, and the Mac
  recomputes it from the bytes it received. If they match, the packet is intact;
  otherwise it was corrupted in transit (noise, a dropped byte) and is discarded.
  Unlike a plain sum, it also catches swapped bytes, because each byte's position
  changes the result. 2 bytes rather than 1: about 1 in 65 536 corrupted packets
  slips through, instead of 1 in 256.
- finishPacket(): sets the sync bytes and seq, then computes the CRC over the raw bytes
  of the struct and stores it in the last field.
- Timer flags: g_subTicks divides 1 kHz to 100 Hz. g_stepDue is the 10 ms
  "step due" signal to loop(). g_inStep and g_overruns detect a step that runs past 10 ms.
- ATOMIC_BLOCK: interrupts are off for a few instructions so the ISR can't cut in.
  It's needed (1) to read the 16-bit g_overruns on an 8-bit CPU without getting half old
  and half new bytes, and (2) to read and clear g_stepDue in one step without losing a tick.
- volatile forces a fresh read from RAM, but it doesn't make a
  multi-byte read safe from the ISR.

**Next:** step 4 datasheet drill (DLPF_CFG / A_DLPF_CFG), step 5 worst-case step time
and overruns at 400 and 100 kHz, step 6 CRC check on the Mac (both print 29B1).

### 2026-11-29 · I2 · IMU at 100 Hz, binary packets · session 2/2 (steps 4–6)

**Status:** I2 complete. All Done-when items met.

**Step 4 · Datasheet drill: digital low-pass filter (RM-MPU-6500A)**

| Register | Field | Value | Bandwidth | Delay |
|---|---|---|---|---|
| CONFIG (0x1A) | DLPF_CFG | 3 | 41 Hz (gyro) | 5.9 ms |
| ACCEL_CONFIG2 (0x1D) | A_DLPF_CFG | 3 | 41 Hz (accel) | 11.8 ms |

- What it does: the chip samples internally at 1 kHz; the DLPF removes content above
  ~41 Hz before we read it every 10 ms.
- Why below 50 Hz: sampling at fs = 100 Hz, only 0–50 Hz (fs/2, the Nyquist frequency)
  is unambiguous. Frequencies f and f +/- k*fs give identical samples, so content above
  50 Hz folds onto lower frequencies (aliasing) and can't be removed afterwards.
  Example: motor shaft vibration at ~166 Hz would appear as a false 34 Hz signal.
- Why not the widest filter (460 Hz, 1.9 ms): it passes aliased vibration and about
  3x more noise (noise \propto \sqrt{bandwidth}). 41 Hz is the widest setting below Nyquist,
  so it has the least delay that still prevents aliasing.
- Trade-off: the accelerometer lags the gyro by ~6 ms. That's acceptable for the
  robot's dynamics (a few Hz) and may be visible in I3's plots.

**Step 5 · Worst-case step time (100 steps per window, ~10 windows)**

| I2C clock | Worst step | Overruns | Share of 10 ms budget |
|---|---|---|---|
| 400 kHz | 1200 us | 0 | 12 % |
| 100 kHz | 2344 us | 0 | 23 % |

- The 1144 us difference matches I1's read-time difference (1150 us): the I2C part is
  as measured.
- The remaining ~600 us is fixed overhead, independent of the bus clock: the bitwise
  CRC over 23 bytes, text printing in the measured step, and timer/serial ISRs.
- **Decision:** keep 400 kHz. It leaves ~8.8 ms for encoder, PI and motor work later.

**Step 6 · CRC check on the Mac**
- C++ crc16() from packet.h on "123456789" -> 29B1. Python
  binascii.crc_hqx(b'123456789', 0xFFFF) -> 0x29b1.
- Meaning: the Mega's CRC matches the official CRC-16/CCITT-FALSE check value and the
  Mac receiver's implementation. 

**Next:** I3, Python receiver and tilt plot (Mon Nov 30): 10 min with zero CRC errors
and zero gaps.

### 2026-12-01 - I3 - Python receiver and tilt plot

Status: I3 done. IMU stream verified end to end, M1 IMU item done.

Setup
- Mac tools in hw/tools/ (packets.py, imu_rx.py, imu_plot.py), run from hw/
  in a venv (hw/.venv). hw/.venv and hw/*.csv are in .gitignore.

Receiver: why drop one byte after a bad CRC, not a whole packet
- A bad CRC means this AA 55 was a false start (e.g. two data bytes that happen
  to be AA 55). The real start can be anywhere in the next bytes. Dropping 27
  bytes could skip it and lose a good packet. Dropping 1 and searching again
  finds it.

10 min rest run (board still)
- Packets: good 59913, bad CRC 0, missing 0
- Period: mean 10.000 ms, min 9.992 ms, max 10.008 ms (+/- 8 us jitter)
- Worst step time: 956 us (under 10% of the 10 ms budget)

  axis  mean          std          spec (41 Hz)  std/spec
  ax    +0.5510 g     3.5 mg       1.9 mg        1.8x
  ay    +0.2034 g     3.2 mg       1.9 mg        1.7x
  az    -0.8117 g     3.1 mg       1.9 mg        1.6x
  gx    +0.758 dps    0.357 dps    0.07 dps      5x
  gy    +0.929 dps    0.150 dps    0.07 dps      2x
  gz    +0.294 dps    0.955 dps    0.07 dps      14x

- Spec (PS-MPU-6500A): accel noise density 300 ug/sqrt(Hz), times sqrt(41 Hz)
  = 1.9 mg rms. Gyro total rms noise 0.1 dps at 92 Hz, scaled by
  sqrt(41/92) = 0.07 dps.
- Accel: 1.6-1.8x spec. Fine: the filter is not a brick wall and the desk vibrates.
  |a| from the means = 1.002 g.
- Gyro: 2-14x spec, too high for noise. The gyro-only angle over the run is a
  smooth hill (goes up, peaks mid-run, back to 0), so the bias drifted down
  during the run (chip warming up after power-on). Std over 10 min counts that
  drift as noise.
- Lesson: let the board warm up ~5 min before recording. The bias is not a
  constant, it drifts slowly. That is why the EKF will estimate it later.

Tilt run (30 s: 5 s still, rock 0-30 deg about x four times, tap)
- Still phase (5 s): accel std 2-3.5 mg (matches spec), gyro std 1.5-1.9 dps.
  Gyro high, probably small hand movements right after putting the board down.
  The gyro sees small rotations much more than the accel does. Noise numbers
  are taken from the 10 min run instead.
- Gyro x bias here +0.55 dps vs +0.76 dps in the 10 min run, so the bias also
  changes between runs.

What broke and the fixes
1. First tilt run: I rotated the board flat on the table (about vertical z, yaw).
   Accel angle atan2(ax, ay) was pure noise because ax and ay are ~0 when flat.
   -> The accel measures tilt relative to gravity and cannot see yaw (needs a
   magnetometer or the gyro). Re-recorded as roll about x.
2. atan2(ay, az) sat at +/-180 deg and jumped on noise: on this board z points
   down (az = -1 g when flat). -> use atan2(ay, -az), so flat = 0 deg.
3. Gyro and accel angles were mirrored: flipping z also flips the sign of the
   angle. -> rate = -(gx - bias).
4. The filter lagged the accel by about tau while the signs were opposite
   (gyro and accel fighting each other). Fixed by 3.

Complementary filter (imu_plot.py --tau)
  roll[k] = alpha * (roll[k-1] + rate[k] * dt) + (1 - alpha) * roll_acc[k]
  alpha = tau / (tau + dt)
- Gyro is trusted for changes faster than ~tau, accel for slower ones.
  Same as a low-pass on the accel plus a high-pass on the gyro, corner
  frequency 1 / (2 * pi * tau) = 0.3 Hz.
- tau = 0.05 s: follows the accel, noisy, jumps on the tap.
- tau = 5 s: follows the gyro, smooth but keeps the drift.
- Chosen tau = 0.5 s: ignores the tap and the accel noise, and gyro drift is
  pulled back within ~1 s.

Next: M0 motor prep 

### 2026-12-03 - M0 - Motor prep

Status: M0 done. Driver and motor tables filled, wiring drawn and checked,
section 1 values chosen.

Driver: Cytron MDD10A Rev2.0 (source: Cytron MDD10A user manual)

  question                              answer
  input style                           PWM + DIR (sign-magnitude), per channel
  5 V logic inputs?                     yes (3.3 V and 5 V)
  motor supply range                    5-30 V (12 V ok)
  current per channel                   10 A continuous, 30 A peak (10 s)
  PWM low (duty 0): brake or coast?     brake (both outputs to GND)
  pins to tie high / jumpers            none
  logic supply                          from the motor supply on board, no 5 V from the Mega

- Brake vs coast: brake = both motor terminals shorted to GND, back-EMF stops
  the motor fast. Coast = all switches off, motor spins down freely.
  The MDD10A always brakes at duty 0.
- Test buttons M1A/M1B spin the motor without the Mega. Never press them while
  the firmware drives the motor.

Motor: JGB37-520 with Hall encoder, 12 V

  item                         value
  no-load speed (output)       178 rpm
  gear ratio                   1:56 (assumed from rpm, confirm in M2)
  no-load current              80 mA
  stall current                not listed, est. 1-3 A (6 W / 12 V = 0.5 A rated)
  encoder                      11 PPR on the motor shaft, 3.3-5 V (use 5 V)

  motor pin   wire     function        goes to
  M1          red      motor +         driver M1A
  M2          white    motor -         driver M1B
  VCC         blue     encoder power   Mega 5V
  GND         black    encoder ground  Mega GND
  C1          yellow   encoder A       Mega pin 2
  C2          green    encoder B       Mega pin 3

- Counts per output rev = 11 * 4 * 56 = 2464
- At no-load: 178 / 60 = 2.97 rev/s * 2464 = 7310 counts/s = 73 counts per 10 ms step.
  At low speed only a few counts per step, so the speed estimate gets coarse
  there (quantization, M3).
- Driver 10 A continuous >> stall ~3 A max. Adapter 5 A is enough for one motor
  on the bench.

Encoder, how it works
- Magnet disc on the motor shaft, two Hall sensors 90 deg apart: two square
  waves A and B (quadrature). Counting edges gives position, which one leads
  gives direction. x4 = counting both edges of both channels.
- A and B go to pins 2 and 3 because those are external interrupt pins: every
  edge runs an ISR right away. ~7300 edges/s is too fast to poll in loop().
  Mega interrupt pins: 2, 3, 18, 19, 20, 21 (20/21 used by I2C).

Wiring (drawing: robot/docs/m0_wiring.pdf)
- 12 V adapter -> driver B+/B-
- Motor M1/M2 -> driver M1A/M1B
- Driver PWM1 -> pin 6, DIR1 -> pin 7, driver GND -> Mega GND
- Encoder VCC/GND -> Mega 5V/GND, C1 -> pin 2, C2 -> pin 3
- Mega on USB. All grounds joined.
- Motor 2 stays disconnected until Phase 2.

What I got wrong in the first drawing
1. No encoder at all: only drew the 2 motor power wires, not the 4 encoder wires.
2. PWM and DIR swapped (Listing 7 wants PWM on 6, DIR on 7).
3. Mixed up the motor's M1/M2 (its power pins) with the driver's M1A/M1B
   (motor 1 output, terminals A and B).

Section 1 values for Listing 7
- kDriver = DriverStyle::PwmDir
- kEncoderPpr = 11
- kGearRatio = 56

Next: M1 spin the motor. Wire from the drawing with 12 V off, paste Listing 7,
set section 1, first spin from the Mac, find the dead-zone duty.