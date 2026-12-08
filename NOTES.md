# DMOTOR bench command cheat sheet

Current fixture status and priorities: [status](docs/system_status.md) and
[next steps](docs/system_bringup_plan.md). Revised boards are awaited; commands
below do not establish the firmware currently installed on the target.

Command reference retained from 2026-11-22. Historical fixture: Zybo Z7-20, original monitor PCB, one motor
board on MON0/J3. Keep motor drive disconnected for these diagnostic procedures.
Commands are Bash unless marked as ESP32/maintenance console commands.

## Host paths and target

Run on the development host; repeat these definitions in a new terminal:

```bash
export DMOTOR_ROOT=/home/rklinkhammer/workspace/dmotor
export EDF_ROOT=/home/rklinkhammer/workspace/edf-dev
export ZYBO_HOST=amd-edf@192.168.1.226
export ESP_PORT=/dev/ttyACM0
cd "$DMOTOR_ROOT"
```

## Complete SD-card image rebuild — FPGA + boot + Linux + export

Run on the development host after defining the paths above:

```bash
cd "$EDF_ROOT"
EDF_DMOTOR_SOURCE="$DMOTOR_ROOT" ./edf --target zybo-z7-20 build --dry-run
EDF_DMOTOR_SOURCE="$DMOTOR_ROOT" ./edf --target zybo-z7-20 build
```

This is the complete pipeline: hardware/IP checks, synthesis/implementation,
matched hardware import, boot firmware and Linux/rootfs build, then SD-image
export. It uses valid build caches; a complete image build does not require
clearing Yocto caches. It builds files only; it does not write an SD card.

Equivalent separate stages (run these instead of the combined command):

```bash
cd "$EDF_ROOT"
EDF_DMOTOR_SOURCE="$DMOTOR_ROOT" ./edf --target zybo-z7-20 hardware
EDF_DMOTOR_SOURCE="$DMOTOR_ROOT" ./edf --target zybo-z7-20 image
EDF_DMOTOR_SOURCE="$DMOTOR_ROOT" ./edf --target zybo-z7-20 export
```

If the current matching hardware bundle has already been built/imported, run
only `image` followed by `export`. If the source/hardware guard rejects that,
use the complete `build` pipeline rather than bypassing it. Stop on any failed
stage; export only after a successful image build.

The export command prints its output directory. Default location:
`edf-dev/artifacts/zybo-z7-20/<run>/` (a configured artifact root may differ).
Use the directory from this successful run, containing:

- `sdcard.wic.xz` — compressed whole-card image, including partition layout.
- `sdcard.wic.bmap` — block map for image writers supporting bmap.
- Boot/kernel/device-tree files and build/source provenance.

To produce an uncompressed image for an SD-card writer, substitute the exact
export directory printed by the command:

```bash
SD_EXPORT="$EDF_ROOT/artifacts/zybo-z7-20/REPLACE_WITH_EXPORTED_RUN"
xz -t "$SD_EXPORT/sdcard.wic.xz"
xz -dk "$SD_EXPORT/sdcard.wic.xz"
ls -lh "$SD_EXPORT/sdcard.wic" "$SD_EXPORT/sdcard.wic.bmap"
```

Write `sdcard.wic` as a **whole-disk image** using your SD-card imaging tool;
select the removable card carefully because writing replaces its contents.
Do not simply copy the WIC file into a mounted partition. Retain the existing
working SD card/image for rollback.

After booting the new card with motor drive disconnected, verify software identity
and perform the explicit first FPGA load:

```bash
cat /usr/share/dmotor/source-version.json
sudo dmotor-load-fpga --dry-run
sudo dmotor-load-fpga
cat /sys/class/fpga_manager/fpga0/state
ls -l /dev/dmotor0
```

The SD rebuild does not flash the ESP32; use the ESP32 commands below separately.

## FPGA hardware only — no Linux/SD image rebuild

Build from the saved source BD/XDC, including the unused-fault-input correction:

```bash
cd "$EDF_ROOT"
EDF_DMOTOR_SOURCE="$DMOTOR_ROOT" ./edf --target zybo-z7-20 hardware --dry-run
EDF_DMOTOR_SOURCE="$DMOTOR_ROOT" ./edf --target zybo-z7-20 hardware
```

`hardware` runs supporting IP/software checks, synthesis, implementation,
timing/DRC checks, XSA/SDT generation, and hardware-bundle import. It does not
build a new Linux rootfs/WIC. `build` instead means `hardware --export-image`.
`python3 tools/build.py project` alone does **not** generate a bitstream.
Do not use an old GUI project for this fix: the authoritative design is
`platforms/zybo-z7-20/vivado/design_1.bd`.

After hardware succeeds, package **only the FPGA firmware recipe**. This converts
and packages the bitstream with the matching production-bound Linux overlay:

```bash
cd "$EDF_ROOT"
EDF_DMOTOR_SOURCE="$DMOTOR_ROOT" ./edf --target zybo-z7-20 bitbake dvrmc-firmware
```

Stop if either command fails. Do not copy older cached artifacts as the new build.
Hardware artifacts: `edf-dev/artifacts/zybo-hardware/<run>/` (unless the artifact
root is overridden). The deployable firmware package is in the Yocto build state.

## Export the packaged FPGA files from Docker

These paths match this workstation's existing local Docker/Yocto setup. If using
another Docker context or a custom `EDF_BUILD_ROOT`, use that build's volume/path.
No `.bit` renaming: use the recipe-produced `.bin` and `.dtbo` together.

```bash
cd "$DMOTOR_ROOT"
export FPGA_RELEASE="zybo-$(date +%Y%m%d-%H%M%S)"
export FPGA_EXPORT="$DMOTOR_ROOT/build/fpga-transfer/$FPGA_RELEASE"
mkdir -p "$FPGA_EXPORT"
set -o pipefail
docker run --rm --entrypoint /bin/bash \
  -v edf-dev-next_build-state:/state:ro \
  edf-dev-next:26.06.1 -c '
    set -euo pipefail
    shopt -s nullglob
    dirs=(/state/builds/zybo-z7-20/tmp/work/*/dvrmc-firmware/*/packages-split/dvrmc-firmware/usr/lib/firmware/xilinx/dvrmc-firmware)
    [ "${#dirs[@]}" -eq 1 ] || { echo "Expected exactly one packaged firmware directory" >&2; exit 1; }
    cd "${dirs[0]}"
    tar -cf - dvrmc-firmware.bin dvrmc-firmware.dtbo hardware-inputs.json
  ' | tar -xf - -C "$FPGA_EXPORT"
(cd "$FPGA_EXPORT" && sha256sum dvrmc-firmware.bin dvrmc-firmware.dtbo hardware-inputs.json > SHA256SUMS)
```

Check `hardware-inputs.json` is the newly imported Zybo bundle before transferring:

```bash
cmp "$FPGA_EXPORT/hardware-inputs.json" "$EDF_ROOT/config/hardware/zybo-z7-20.json"
scp -r "$FPGA_EXPORT" "$ZYBO_HOST:~/"
```

The target directory is `~/zybo-YYYYMMDD-HHMMSS`; note the exact release name.

## Install and dynamically load FPGA on Zybo

The existing `dmotor-load-fpga` is a **first-load-after-boot** helper. It refuses
an already operating FPGA, existing overlays, or `/dev/dmotor0`. It does not
perform a live unload/reload. Use a reboot between bitstream versions; no SD
rewrite is required. Never reload the FPGA while a daemon owns the controller.

On the Zybo, substitute the actual release name:

```bash
FPGA_RELEASE=zybo-YYYYMMDD-HHMMSS
cd "$HOME/$FPGA_RELEASE"
sha256sum -c SHA256SUMS
sudo mkdir -p "/lib/firmware/xilinx/$FPGA_RELEASE"
sudo install -m 0644 dvrmc-firmware.bin dvrmc-firmware.dtbo hardware-inputs.json \
  "/lib/firmware/xilinx/$FPGA_RELEASE/"
```

Leave the previous release installed for rollback. In `dmotor-maint`, enter `q`;
stop its daemon with Ctrl+C. Then on the Zybo:

```bash
pgrep -a dmotord
sudo reboot
```

Reconnect after reboot. With drive disconnected, load the selected release:

```bash
FPGA_RELEASE=zybo-YYYYMMDD-HHMMSS
sudo dmotor-load-fpga --dry-run --firmware-dir "/lib/firmware/xilinx/$FPGA_RELEASE"
sudo dmotor-load-fpga --firmware-dir "/lib/firmware/xilinx/$FPGA_RELEASE"
cat /sys/class/fpga_manager/fpga0/state
ls -l /dev/dmotor0
```

Expected manager state: `operating`. If the helper refuses loading, inspect its
message; do not force-remove overlays. Loading does not enable motors.
Rollback uses the same reboot/first-load procedure with the retained prior directory.

## ESP32 images — choose the profile before building/flashing

| Profile below | Application / purpose | Defaults and important differences |
|---|---|---|
| `automatic_bringup` | **Current single-motor bring-up** | Continuous HB/status, automatic motor-0 permit from physical inputs; no ESP32 commands; see [procedure](docs/prototype_motor_driver.md) |
| `motor0_commissioning` | Restricted final-PCB motor-0 permit | Opt-in `permit60`; synthetic HB; first validate unpowered; see [procedure](docs/prototype_motor_driver.md) |
| `bench` | Current PCB UART/U1 and synthetic HB | GPIO21 HB, GPIO48 LED; USB detector fix; `hb10`, `hb600`, `stop`; CPU permits LOW |
| `sensor_health` | Physical INA health/freshness | Current default 10,000 cycles; no acquisition UART, HB LOW; verify fitted INA address |
| `ina_timing` | Bounded INA + battery ADC timing | 1 kHz tick, 100 cycles by default; HB/permits inhibited |
| `prepcb` | Concurrent real-input INA/ADC acquisition + UART | 10,000 acquisitions; earlier fixture address preference 0x44 |
| `prepcb_synthetic` | Synthetic acquisition + UART | Fake sensor inputs; diagnostic only |
| `prepcb_fault` | Synthetic acquisition + injected errors | Default 20 ms delay every 25 cycles; menuconfig can select I/O-only failure |
| `probe100` | Legacy raw-timeout characterization | 100 Hz tick; intentionally bypasses zero-tick timeout rejection; no health qualification |
| `prepcb_hb3` | Legacy breadboard UART/U1 | **GPIO3 HB, not final-PCB wiring. Do not use for current fixture.** |
| `build_check` | Acquisition/policy compilation checks | Build only; not an operational monitor or a sensor workload test image |

There is no separate qualified operational monitor image in this list. The older
100-cycle sensor-health captures used a previous/default configuration; set
`DMOTOR_HEALTH_CYCLES=100` in menuconfig if you want that length now.

Paste this helper into the **host Bash terminal**, after the path definitions:

```bash
esp_image() {
  local profile=${1:?Specify profile}
  shift
  local project defaults=sdkconfig.defaults out
  case "$profile" in
    automatic_bringup) project=diagnostics/bench; defaults=sdkconfig.automatic.defaults; out=automatic_bringup/esp32 ;;
    motor0_commissioning) project=diagnostics/bench; defaults=sdkconfig.commissioning.defaults; out=motor0_commissioning/esp32 ;;
    bench) project=diagnostics/bench; out=usb_connection_fix/bench ;;
    prepcb_hb3) project=diagnostics/bench; defaults=sdkconfig.prepcb.defaults; out=prepcb_hb3/esp32 ;;
    sensor_health) project=diagnostics/sensor_health; out=sensor_health_long/esp32 ;;
    ina_timing) project=diagnostics/ina_timing; out=ina_timing/esp32 ;;
    prepcb|prepcb_synthetic|prepcb_fault|probe100)
      project=diagnostics/ina_timing; defaults="sdkconfig.$profile.defaults"; out="$profile/esp32" ;;
    build_check) project=build_check; out=compile_check/esp32 ;;
    *) echo "Unknown ESP32 profile: $profile" >&2; return 2 ;;
  esac
  local action
  local port_args=()
  for action in "$@"; do
    case "$action" in
      flash|monitor)
        [ "$profile" != build_check ] || { echo 'build_check is build-only' >&2; return 2; }
        port_args=(--port "${ESP_PORT:-/dev/ttyACM0}") ;;
    esac
  done
  "$DMOTOR_ROOT/../esp32-dev/esp32" \
    --project "$DMOTOR_ROOT/software/esp32/$project" --target esp32s3 \
    "${port_args[@]}" idf \
    -B "$DMOTOR_ROOT/build/$out/build" \
    -D SDKCONFIG="$DMOTOR_ROOT/build/$out/sdkconfig" \
    -D SDKCONFIG_DEFAULTS="$defaults" --no-ccache "$@"
}
```

Build and flash are separate actions. Examples (substitute any profile above):

```bash
esp_image bench build
esp_image bench flash monitor
esp_image sensor_health menuconfig
esp_image sensor_health build
esp_image sensor_health flash monitor
esp_image prepcb build
esp_image prepcb flash monitor
esp_image prepcb_synthetic build
esp_image prepcb_synthetic flash monitor
esp_image prepcb_fault menuconfig
esp_image prepcb_fault build
esp_image prepcb_fault flash monitor
esp_image ina_timing build
esp_image ina_timing flash monitor
esp_image probe100 build
esp_image probe100 flash monitor
esp_image build_check build
# Legacy breadboard only:
# esp_image prepcb_hb3 build
# esp_image prepcb_hb3 flash monitor
```

`menuconfig` saves to the selected profile's sdkconfig. Saved settings override
defaults. Always check the startup banner: actual INA address (motor0 design is
0x40; old loose fixture was 0x44), expected config, cycle count, synthetic/injection
settings and HB GPIO. Sensor-health nominal config is 0x4127; mismatch test is
0x411f, then restore 0x4127. Do not use 0x4125/0x4126 for that mismatch test.
For I/O-only injection in `prepcb_fault`, disable `DMOTOR_INJECT_DELAY`.

Clean rebuild retaining saved settings:

```bash
esp_image bench fullclean
esp_image bench build
```

For a fresh configuration too, move the selected profile directory aside first
(e.g. `build/usb_connection_fix/bench` for `bench`), then build again. Preserve any
custom fitted-address settings before doing so. `fullclean` alone does not reset
sdkconfig. Use the same profile path for menuconfig, build and flash.

## ESP32 USB console / recovery

| Command | Effect |
|---|---|
| `help` | Show current image's commands |
| `gpio` | Periodic raw-input/HB reports |
| `hb10` | Explicit synthetic 50 Hz HB, at most 10 seconds |
| `hb600` | Same HB, at most 600 seconds for recovery/IO work |
| `stop` | Stop HB and drive it LOW |
| `quiet` | Stop periodic reports; HB continues |

These commands apply to the bench image. It does not echo typed input. Press
Enter. Active HB runs cannot be extended; `stop` then start a fresh run if needed.
HB stops on expiry, detected USB loss, missed deadline, reset or terminal UART
failure. Synthetic HB is not sensor-qualified health and never grants permits.

Monitor exit: **Ctrl+]**. If boot says `waiting for download`, release BOOT and tap
RESET/EN once. To recover a board that cannot enter flashing: hold BOOT, tap RESET,
release BOOT, then flash. Native USB normally appears as `/dev/ttyACM*`; inspect
`ls -l /dev/serial/by-id/` if the port changed. USB-to-UART flashing requires its
own device path; these images send their application console to native USB.

## Zybo UART and HALT bench commands

Confirm monitor UART is `/dev/ttyPS1`, exclusively owned, with no getty on it:

```bash
sudo dmotor-uart-test /dev/ttyPS1 100
# Repeat during hb600 for UART/HB coexistence.
```

Production-access fixture inventory:

```bash
ls -l /dev/dmotor* /dev/uio* 2>/dev/null
pgrep -a dmotord
cat /usr/share/dmotor/source-version.json
```

Start service (first Zybo terminal):

```bash
sudo dmotord --externally-inhibited /dev/dmotor0 \
  /usr/share/dmotor/inhibited-example.conf
```

Second Zybo terminal: `sudo dmotor-maint`. With bumper LOW, STOP released
(`STOP40=0`), SW0 released and HB running: `r` requests recovery, `s` reports
status, `!` requests HALT, `q` requests HALT and quits. Leave motion commands
unused for the HALT wiring test. The example has zero gains/duty limits.

Current blocker: unused FPGA physical-fault inputs 1–3 were tied HIGH. Source is
corrected; a rebuilt/loaded FPGA and successful `r` are still required. ESP32
permits remain LOW. `r` is PL preparation, not complete operational ARM/recovery.

For the separately built timeout diagnostic daemon, transfer from the host:

```bash
scp "$DMOTOR_ROOT/build/cleanup-diagnostic-arm/build/dmotord" \
  "$ZYBO_HOST:~/dmotord-diagnostic"
```

Stop the old client/daemon first; then on Zybo:

```bash
chmod +x ~/dmotord-diagnostic
sudo ~/dmotord-diagnostic --externally-inhibited /dev/dmotor0 \
  /usr/share/dmotor/inhibited-example.conf --commissioning > ~/halt-test.log 2>&1
# Another terminal:
# sudo dmotor-maint
# tail -n 24 ~/halt-test.log
```

Logs end with `engine_faults,protection_faults`; protection value 4 means physical
fault. Diagnostic timeout fields are hexadecimal: `cl` cleanup, `st` controller,
`hb` monitor, `rst` core reset, `req` cleanup request, `ses` session.

## Manual encoder check on the current production image

`dmotor-encoder --externally-inhibited 0` requires the alternate UIO inspection
binding. The `0` is a UIO index, not a motor number. The current `/dev/dmotor0`
production image has no `/sys/class/uio/uio0/name`; use the maintenance client
instead. Do not change overlays or driver bindings for this test.

With motor drive disconnected and encoder supply/buffer levels verified, start
one inhibited daemon as above (reuse it if already running), then `sudo dmotor-maint`
in another terminal. Start `hb600` on ESP32, release SW0/STOP and ensure bumper LOW.
Enter `r` once and confirm acceptance, then `s` to record starting positions.
Manually turn the shaft a known number of revolutions; enter `s` again and record
the motor-0 count difference. Repeat in reverse and verify channels 1–3 remain
unchanged. Keep motors disabled: do not enter `e` or motion commands. Do not enter
`r` between readings; it resets position epochs. Finish with `q` (HALT and quit).

## References

- [Current status](docs/system_status.md), [bring-up sequence](docs/system_bringup_plan.md), [G2 evidence](docs/gates/G2.md)
- [Zybo build/deployment](../edf-dev/docs/zybo.md)
- [PCB heartbeat](docs/board_heartbeat.md), [UART/U1](docs/u1_gpio_bench.md)
- [Sensor health](docs/monitor_next_steps.md), [acquisition profiles](docs/prepcb_acquisition.md)

## Powered pulse default — 2026-11-27

The default is now **30 seconds**, requiring updated Zynq `dmotord` and
`dmotor-maint` (not FPGA/ESP32). Ready ARM binaries and the copy/launch instructions
are in [the prototype procedure](docs/prototype_motor_driver.md#pulse-duration-update--2026-11-27).
Expected startup: `pulse_us=30000000`. Duty updates do not extend the pulse.

## Current one-terminal motor test bundle

Use `build/motor-test-30s.tar.gz`, containing matched ARM `dmotord`, `dmotor-maint`,
249/1 config and `run-motor-test`. Copy/extract instructions are in
[the prototype procedure](docs/prototype_motor_driver.md#install-the-matched-software-bundle--current-launch-method).
Run `sudo ~/motor-test-30s/run-motor-test` on the target. It selects ±100% direct
duty, 30-second pulses, redirects logs and cleans up its daemon when the client
exits. Stop the old daemon first. Existing FPGA and automatic ESP32 firmware stay.
