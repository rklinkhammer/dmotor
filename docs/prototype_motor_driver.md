# Restricted final-PCB motor-driver experiment

Adopted 2026-11-24 at the operator's direction (D12). One populated channel,
final monitor/motor PCBs, Zybo, raised vehicle and unloaded wheel. Full system
G3–G5 qualification is deferred; this is a supervised driver experiment.

## Working parameters

- Motor: 37GB-520-30F, **249 decoded counts/output revolution**, software ratio
  249/1 until further notice. Ten turns: -2490; ten reverse: +2492, ending +2.
- Manual forward currently decreases counts. Determine powered direction before
  speed control. About 3 QA cycles/motor rev and 20.75:1 gearing are inferred.
- Operator-selected supply: **12 V, 2.9 A current limit**, not yet reported set or
  measured. This is a supply limit, not a verified winding-current clamp.
- Advertised 360 RPM and nominal 95.25 mm wheel are reference values, not measured
  limits. Breakaway duty, operating current and final powered polarity are unknown.
- ITRIP passive network is confirmed at approximately 9 kΩ; actual chopping
  remains unmeasured. First rotation at `p 100` is reported; see the latest results below.

## ITRIP measurement before motor power

The PCB nets are TP1 = ITRIP and TP2 = GND. RV1 connects ITRIP to ITRIP_SET;
R13 connects ITRIP_SET to ground. The board documentation specifies a 6.8 kΩ
series floor at R13, but its design default is DNP: inspect the actual part.

1. Disconnect all supplies, USB and harness power; allow capacitors to discharge.
2. Remove the socketed Pololu carrier for an unambiguous passive-network reading.
   Measure resistance from TP1 to TP2. An open reading can mean R13 is unpopulated.
3. With R13 fitted at 6.8 kΩ, adjust RV1 for about **9.0 kΩ total** at TP1/TP2
   (approximately 2.2 kΩ in RV1). Do not short TP1 to ground.
4. Record the resistance and fitted R13 value, reinstall the carrier unpowered,
   and keep motor outputs disconnected for the electrical checks below.

The exact DRV8263H six-level input table specifies 8–10 kΩ for the lowest enabled
band (9 kΩ nominal), selecting a 1.2 V internal comparison reference. Grounding
ITRIP disables regulation. This reference is not a target DC voltage to trim at
TP1. Source: [TI DRV8263-Q1 datasheet, tables in sections 6.4 and 7.3.3.3](https://www.ti.com/lit/ds/symlink/drv8263-q1.pdf).

The unmodified carrier has approximately 0.300 V/A IPROPI sensitivity, so the
lowest band corresponds nominally to 1.2 / 0.300 = **4 A**. A 2.9 A winding current
would correspond to about **0.87 V at IPROPI relative to ground** during valid
current-sense intervals, not at TP1. Use a scope for PWM current observations;
a DC average is not peak-current verification. The trimmer alone cannot select
2.9 A on the standard carrier. Do not alter its sense resistor in this step.
[Pololu carrier current sensing and limiting](https://www.pololu.com/product/5238).

Resistance verifies the selected configuration, not actual chopping behavior.
Verify behavior with a separately bounded electrical load/current measurement;
do not stall the motor to force a trip. Supply-current limiting and driver
winding-current regulation are separate. Record their limitations before a spin.

## Automatic ESP32 image — current workflow (2026-11-25)

This replaces the manually coordinated `motor0_commissioning` workflow. The
`automatic_bringup` profile starts 50 Hz HB at boot, reports status once per second,
and automatically permits motor 0 when STOP40=0, HALT39=0 and nFAULT12=1.
No `gpio`, `hb600`, `permit60`, USB connection, ARM button or permit window is
required. USB is an optional status display only. Channels 1–3 remain OFF because
only motor 0 is fitted. UART diagnostics remain available but do not qualify HB.

**Behavior:** STOP/HALT/motor-0 fault removes CPU permission; clearing these inputs
restores permission automatically. Continuous HB is not sensor-qualified health.
The ESP32 cannot clear a Zynq fault latch or issue motion; `dmotor-maint` remains
in control. Sensor policy and operational ARM/recovery are not implemented by this
image. This is functional bring-up firmware, not qualified operational firmware.
Physical HALT/STOP gating remains wired. No claim of independent task-stall/FPGA
failure coverage is made. ESP32 reports do not block the GPIO owner task.

With motor power disconnected, use the [NOTES](../NOTES.md) helper:

```bash
esp_image automatic_bringup build
esp_image automatic_bringup flash monitor
```

Expected banner: `AUTOMATIC BRINGUP`. Status reports `AUTO BRINGUP HB=50Hz`,
PERMIT0 and raw STOP/HALT/nFAULT. You can close the ESP32 monitor after checking
startup; USB disconnect does not stop HB or permission. No FPGA update is required. The 2026-11-27 30-second pulse change requires
replacing `dmotord`; update `dmotor-maint` as well for its displayed duration. Keep the measured 249/1 target configuration.

## Install the matched software bundle — current launch method

The original target daemon still has a one-second limit. Updating only the menu
cannot change it. Use the matched ARM binaries and configuration in
`build/motor-test-30s.tar.gz`; this sets a **30-second pulse and ±100% duty range**.
No FPGA or ESP32 update is required: retain the already-running automatic image.
Physical STOP/HALT/nFAULT handling remains. This bundle is direct duty, not a
velocity-tuned profile; `v` requires a separate configuration/mode later.

On the workstation, from the repository root:

```bash
scp build/motor-test-30s.tar.gz amd-edf@192.168.1.226:~/
```

On the Zybo, quit the old maintenance client with `q`. With motor power disconnected,
stop its old daemon and extract the bundle:

```bash
sudo pkill -INT -x dmotord
# If no daemon is running, pkill may report no match; that is harmless.
tar -xzf "$HOME/motor-test-30s.tar.gz" -C "$HOME"
sudo "$HOME/motor-test-30s/run-motor-test"
```

This verifies checksums, starts the bundled daemon with telemetry redirected,
waits for readiness, verifies `pulse_us=30000000` and the 100% ceiling, and opens
the bundled maintenance client in the same terminal. `q` halts and exits; the
launcher then stops its daemon. No system binary is overwritten. Do not fall back
to plain `sudo dmotor-maint` with an old daemon still running.

In maintenance:

```text
m 1
r
s
```

Expected recovered status is `0x10` (operator already observed this). No ESP32
command is needed. If blocked, inspect SW0, STOP and optional ESP32 raw status;
do not assume the new firmware clears external or Zynq-side faults.

## Next test — motor power disconnected

With HALT clear and STOP closed, permission should rise automatically. Measure
monitor J3 pin 7 / motor J4 pin 7 and motor R6 pad 2 (DRVOFF). With logic supply
present and nFAULT0 HIGH, expect gated permit HIGH and DRVOFF LOW.

Use `!` in maintenance: HALT should rise, permit fall and DRVOFF rise. Use `r`:
HALT should clear and permission return automatically. Press/release J9 STOP and
observe permission follow the input; a Zynq latch, if present, still requires `r`.
This active-permit electrical result remains unreported. Existing HALT/ENABLE,
HB-loss, recovery and STOP-input passes do not need repeating in full.

Then use `e`, `s`, `p 5` to examine PWM/direction without motor drive power.
Confirm output stops at the 30-second deadline, and `!` stops it early.
Zero/expiry requires Zynq `r`, `e` and a fresh `p`; there is no ESP32 rearm step.
The automatic ESP32 permit itself is not a pulse-duration limit.

## First powered pulse

Use the raised unloaded wheel, one motor, selected 12 V/2.9 A bench supply setup,
and the measured ITRIP resistance below. Record actual current and DRVOFF/PWM
behavior. Start with a short low-duty pulse, stop before reversal, and do not hold
PWM on a stationary motor. The earlier HB3 50% ceiling is not inherited. No loaded
or deliberate-stall test is included. Choose any increased ceiling after reviewing
the initial current/direction result, restarting the daemon to change its ceiling.

Record encoder delta within the same reset epoch, direction, current, duty and
stop response. Direct-duty velocity fields remain zero; this does not indicate
that a turning motor is stationary. Velocity tuning follows these driver results.
`q` halts and exits maintenance; the launcher automatically stops its daemon after maintenance exits.

## Current evidence and remaining measurements

- R13 fitted **6.8 kΩ**, TP1–TP2 approximately **9 kΩ total**, RV1 approximately
  **2 kΩ**: operator-confirmed. Passive ITRIP selection check passes; actual
  chopping behavior is not measured. Do not repeat the resistance test for paperwork.
- 249/1 encoder calibration retained. Zynq daemon version 0.10.1 / commit
  `4e3033eb9d6b8b7e0b09d6309fed915f88469099` accepts powered-mode arguments.
- Redirected daemon output restored maintenance responses; `m 1`, `r`, `s`
  succeeded with status `0x10`, all positions zero. That daemon has the earlier one-second limit; deploy the updated daemon for 30 seconds.
- Automatic image: host logic tests and the ESP32-S3 build pass. Artifact identity
  is in `build/automatic_bringup/esp32/artifact-identity.json`; not flashed. No electrical or powered success
  is inferred from software tests. First powered rotation has since been reported; active-permit levels and repeatability
  remain open; full-system qualification remains deferred.

## Pulse duration update — 2026-11-27

Operator requests a **30-second default powered pulse**. Duration begins at the
first nonzero duty command; updates do not extend it. `p 0`, `t`, `!`, client loss
and faults retain their earlier stopping behavior; expiry requires rearm. This
requires a daemon software update, not an FPGA or ESP32 rebuild. Update the
maintenance client too so its help reflects the new default.

Operator reports 3 mA at requested 100% and 1.5 mA at 50%, with voltage reaching
0.14 V before stop. Measurement location and accepted applied duty are not yet
established. These observations do not establish a software ramp: direct mode
publishes duty directly, bypassing the velocity ramp/PI path. Verify duty at EN,
DRVOFF and the differential output voltage during the longer observation window.
A startup duty ceiling below the requested percentage rejects the command.

The matched distribution is `build/motor-test-30s.tar.gz`; use the installation
section above. Its launcher selects 100% maximum and zero minimum duty, so `p 50`
and `p 100` are accepted when the controller is ready. It does not automatically
enable or start the motor. Source fingerprint and startup limits identify the
updated build even though the product version remains 0.10.1.

## First reported motor rotation — 2026-11-27

Operator reports motor rotation at `p 100`, with no deliberate wiring change,
and approximately 300 mA on the bench supply before the motor stopped. Whether
this is total or incremental current, the duration and the stopping cause remain
unconfirmed. nFAULT reportedly glitches at a transition; exact timing/width and
physical DRVOFF response remain unverified. Earlier failures are not resolved.

Operator reports missing local bulk capacitance across carrier VIN/GND and confirms
the carrier has mounting holes for it. **Installation and glitch retest are deferred
at the operator's request.** Board README specifies C1 100 µF / 25 V on BUS12 and
C2 100 nF nearby. When populated, repeat a bounded test capturing carrier VIN and
nFAULT together. Supply disturbance remains a hypothesis. Preserve this follow-up
without requiring the completed UART/HB/manual encoder tests to be repeated.

## Next functionality — single-motor characterization

Continue with the current automatic ESP32 image and one Zynq maintenance terminal.
No new image or command interface is needed. Use the current accepted duty ceiling;
commands above the daemon's startup ceiling are rejected. Keep the raised, unloaded
wheel setup. The 30-second pulse is a maximum window, not a required run duration.

1. **Commanded stop and restart.** From `r`, `e`, `s` (ready `0x111`), request a
   known working positive duty. While it turns, enter `p 0`; record whether PWM
   disappears and the wheel coasts to a stop. Confirm another nonzero `p` is
   rejected until `r`/`e`. On a separate run check `!`, HALT state and physical
   stopping. This establishes a functional result; it does not by itself resolve
   the earlier DRVOFF voltage discrepancy.
2. **Powered direction and encoder sign.** For each run, issue `r`, `e`, `s`, note
   starting position, then a short positive duty command, `s`, and `p 0`. Record
   physical wheel direction and final position with `s` before the next `r`.
   Wait for complete stop. Repeat with negative duty (for example `p -50` only
   if 50% is a working duty within the configured ceiling). Opposite commands
   should produce opposite physical rotation and encoder deltas. Do not assume
   vehicle-forward sign from the earlier manual rotation label.
3. **Duty response.** Test separate short runs at selected magnitudes such as
   25%, 50%, 75% and the already demonstrated 100%, within the configured ceiling.
   Record start/no-start, direction, current, position change and elapsed time.
   End a stationary run promptly rather than waiting out the pulse. Find the
   lowest reliable starting duty in each direction; sustaining duty is a separate
   observation after the motor has started. Use `r`/`e` after each zero/expiry.
4. **Duration/expiry.** Check the daemon banner for `pulse_us=30000000` and record
   elapsed time to automatic stop on a suitable run. Do not assume the earlier
   stop was expiry: deployed duration and stop cause were not supplied. Duty
   updates must not extend the original deadline.
5. **Next software function: velocity control.** After direction/feedback and
   repeatable stop/duty results, prepare a separate conservative velocity profile
   using 249/1. Do not use `v` with the direct-duty daemon or treat its zero
   `measured_mrpm` field as actual speed. No PI gains or motor time constants have
   yet been measured; do not invent tuning from the single 300 mA observation.

| Duty (%) | Physical direction | Start/final counts | Elapsed seconds | Supply current (total) | Stop command/result | nFAULT observation |
|---|---|---|---|---|---|---|
| +100 (reported) | Not recorded | Not recorded | Not recorded | Approximately 300 mA reported; total vs increment not confirmed | Motor stopped; cause unconfirmed | Glitch at transition reported |

For an approximate average output speed, use
`RPM = abs(final_counts - initial_counts) * 60 / (249 * elapsed_seconds)`.
Counts and elapsed time must cover the same interval without `r` between them;
including acceleration/coast gives interval-average speed, not steady-state speed.

Deferred electrical work remains tracked: local bulk capacitor installation,
VIN/nFAULT transient capture, earlier probing-related reset, physical DRVOFF
response and actual current chopping. Do not label these resolved or claim full
G6 acceptance from a successful spin. If they interrupt a functional run, record
that run as inconclusive rather than assuming its speed/current result is valid.

## Carrier-to-PCB design review — 2026-11-27

Reviewed current motor-board schematic, exported XML netlist, placed U1 footprint
and local HeaderRows library against the Pololu 5238 schematic and top/bottom
carrier photographs. This checks current design files, not the fabricated revision
or installed module orientation. Hardware repository HEAD at review: 36aa866.
No PCB, footprint or firmware change was made by this review.

Sources: [carrier page](https://www.pololu.com/product/5238),
[carrier schematic](https://a.pololu-files.com/picture/0J13947.1200.png),
[PH/EN wiring photograph](https://a.pololu-files.com/picture/0J13954.1200.jpg).

The control header order matches: VM, GND, VDD, SLEEP, DRVOFF, EN, PH, DIAG, SR,
ITRIP, MODE, FAULT, IPROPI. The footprint power-row pairs match VIN/OUT1/OUT2/GND.
U1 is placed at 180 degrees; inspect the actual labeled pads rather than assuming
left/right orientation from the unrotated carrier photograph.

| Function | PCB connection checked | Finding |
|---|---|---|
| Motor supply | BUS12 to carrier VIN; carrier VM left externally unconnected | Carrier internally supplies VM through reverse-polarity protection |
| Logic/wake | Monitor +3V3 to VDD and SLEEP | Matches intended supply/wake function |
| PWM | J3.2 through R1 1k to EN; R2 100k to GND | No EN/PH swap in current design |
| Direction | J3.3 through R3 1k to PH; R4 100k to GND | Independent direction input exists; physical switching unverified |
| Mode/slew | MODE and SR to GND | PH/EN mode and fastest slew selected |
| Shutdown | R6 10k from +5V to DRVOFF; Q1 collector to DRVOFF | PERMIT LOW must release pull-down; polarity is not reversed |
| Permission | J4.7 through R7 4.7k to Q1 base; R8 100k base/emitter | Emitter returns through STOP_CHAIN; no carrier PERMIT pin |
| Fault | Carrier FAULT to J4.6; R9 10k pull-up to monitor +3V3 | Additional pull-up parallels carrier pull-up |
| DIAG | R5 9.1k to GND | Check fitted part; not an inversion of DRVOFF |
| Bulk | Actual schematic/PCB C1=220u 25V on BUS12 | README's 100u is stale; earlier advice based on it was incorrect |

Important assembly distinction: the carrier exposes an auxiliary GND pad next to
DRVOFF for optional jumpering. A bridge there forces DRVOFF LOW regardless of Q1;
our design must not add that always-enabled jumper. This is a specific hypothesis,
not an observed bridge. Check unintended shorts as well as intended continuities.
The published carrier schematic shows no populated external DRVOFF pulldown.

Correction: the optional capacitor holes on the carrier are **VM/GND**, after
reverse-polarity protection, not VIN/GND. Motherboard C1 is on upstream BUS12/VIN.
The manufacturer's general recommendation is at least a few hundred microfarads;
installed capacitance and voltage-transient behavior remain unverified.

KiCad DRC: zero routing violations and zero unconnected items. Schematic-parity
check reports only four extra mounting-hole footprints H1–H4, no electrical-net
mismatch. Reports were generated without saving/refilling the PCB.

Conclusion: no polarity or header mapping error found in current design files.
Low DRVOFF with low PERMIT remains inconsistent with this circuit. Inspect the
carrier's auxiliary GND/DRVOFF jumper area before lifting Q1. If no unintended
bridge exists, isolating Q1's collector is still a way to distinguish transistor
pull-down from carrier/input loading. Lack of reverse separately requires checking
PH at the actual carrier during positive/negative accepted commands; a correct
PWM waveform alone does not prove direction reaches PH.

## Monitor permit firmware validation — 2026-11-27

Operator reports gated PERMIT never asserts with the motor board disconnected.
Reviewed automatic image source, built sdkconfig, compile source selection and
monitor schematic/placed pad nets. No firmware polarity or GPIO mapping error
found. Host GPIO diagnostic tests pass, including all eight combinations of
STOP/HALT/nFAULT0 and automatic restoration. No firmware change or flash performed.

- `main.cpp` initializes GPIO8–11 LOW, then enables GPIO outputs before task start.
- `automatic_bringup.cpp` owns GPIO8 and updates every 1 ms. GPIO8 is HIGH iff
  STOP40=0, HALT39=0, nFAULT12=1. Other permits remain LOW. The compiled profile
  selects this source, not the always-inhibited `gpio_diagnostic.cpp`.
- ARM41, ALERT47, absent-channel faults, USB attachment, UART activity, PWM commands
  and sensor policy are not software permit prerequisites in this profile.
- HB21 is independent 50 Hz. A constant sampled HB level in one-second reports
  does not show that the physical heartbeat is stuck.
- Status PERMIT0 is the commanded value, not pin readback or connector feedback.

Physical chain: ESP32 GPIO8 (U1 pad 12) -> U5 pin 1; U5 pin 2 = ENABLE;
U5 pin 3 -> monitor J3 pin 7. ENABLE comes from U3 watchdog output pin 8 through
R18=10k, with R19=100k pulldown and Q2 HALT pull-down. U3 WDI pin 6 receives HB21.
Thus connector PERMIT = CPU PERMIT AND hardware ENABLE. Zynq PWM does not assert
this signal; Zynq HALT can inhibit it. U5 power is pin 14 (+3V3), pin 7 (GND).

With motor power/harness disconnected, use the existing temporary STOP-chain
jumper setup and verify raw STOP40=0/HALT39=0/nFAULT12=1. Measure without LA1010
first: U5 pin 1 approximately 3.3 V, pin 2 approximately 3 V (series/pulldown
network), pin 3 approximately 3.3 V. If pin 1 is LOW despite PERMIT0=1, investigate
GPIO8 pad/path/loading or installed firmware. If pin 1 HIGH and pin 2 LOW, trace
watchdog/HALT ENABLE. If both inputs HIGH and output LOW, check U5 power, assembly
and loading. Remove temporary STOP-chain jumper before reconnecting the board.
