# Active system decisions

Current accepted user/project choices, not a list of unresolved alternatives.
[Open issues](open_issues.md) retain proposals requiring disposition.

## Release and review ownership

- **D01 — First release:** commissioning-only, explicitly selected by Robert
  Klinkhammer when implementation began on 2026-11-04. Includes the integrated
  monitor, deliberate ARM/recovery and qualified motor operation. Vehicle planning,
  odometry/localization integration and GV are deferred to a later release.
- **D02 — Gate ownership:** Robert Klinkhammer is accountable owner and reviewer
  for the gate roles, using time-separated self-review of recorded evidence.
  This is not independent assurance. Gate records need separate preparation/review
  timestamps and explicit dispositions. Operational spotter requirements still apply.
- **D03 — Execution:** begin B1/G1d extraction and G1 work-package preparation.
  Starting the plan does not adopt v4, select an R4 circuit or approve unknown limits.

- **D04 — Hardware-test pause and next focus (2026-11-06):** Robert pauses
  further physical testing until the monitor and motor boards are available.
  Preserve U0 PASS; U1 is implemented/build-tested but not physically qualified.
  Begin autonomous-motion architecture discussion. D01 commissioning-first scope
  remains unchanged; this does not select middleware, sensors or an external host.

## Technical baseline retained from the reviewed plan

The following decisions were consolidated in the plan at `20f5972`; implementation
and qualification status is maintained separately in [system status](system_status.md).

1. **Repository ownership:** dmotor owns PL, PS, `software/esp32/`, and shared monitor
   schema/vectors in `software/protocol/monitor/`. `motor-interface-integrated`
   owns ordered PCB/assembly/harness sources. `edf-dev` owns Zynq build/deployment
   tooling; `esp32-dev` owns the native ESP-IDF Docker environment. No firmware fork.
2. **Pins:** `mon_hb` = CK_IO2/U13; `coast_req` = CK_IO3/V13. Monitor UART uses
   `mon_tx` CK_IO0/T14: **PL TX → monitor RX**;
   `mon_rx` CK_IO1/U12: **monitor TX → PL RX**, 115200/8N1. Earlier CK_IO4/5 choices are superseded.
   U13's PUDC_B relationship is not a configuration-time safety guarantee.
3. **Preserved interfaces:** physical_faults[3:0] names system-level fault sources,
   not motor identities; input 0 is assigned to bumper contact (D07). It remains
   in the controller, currently
   tied inactive in the saved BD; future routing is separate work. drive_enable
   remains internal GPIO diagnostic readback, not an external permission signal.
4. **Software ownership:** the daemon exclusively owns the controller. Every
   application calling it uses `dmotor_client`. Independent protocol tests and
   explicitly inhibited UIO board diagnostics retain their distinct scopes.
5. **Control (2026-11-07):** retain the 1 ms control loop; PS executes fixed-point
   velocity estimation, ramps and PI. PL retains scheduling, encoder capture, PWM
   and independent protection. PS also owns position/trajectory/vehicle behavior. No restoration of the legacy FPGA command
   ring. Current runtime requires global rearm after STOP/disable.
6. **Output meanings:** controlled velocity STOP decelerates selected channels;
   DISABLE immediately inhibits a channel; neither asserts global coast. Disabled
   EN with monitor permits high can brake, not coast. Direct-duty STOP disables.
   Global HALT requests all-channel coast through the monitor gate.
7. **Current commissioning timing:** 100 ms authorization, 20 ms refresh, 100 Hz
   target publication, 100 ms target timeout and 500 ms client lease are the initial
   policy. They require target measurements, not merely matching constants; see
  SYS-18 in the requirements matrix.
8. **Development baseline:** PS C++14, clang-format/clang-tidy 18, native UBSan/tests;
   ESP-IDF tools stay separate. No build, connection or service start automatically
   arms, enables motion or flashes hardware.

Recovery v4 remains a **proposal**, including its exact transition semantics and
acceptance targets. Its corrections replace the withdrawn XDC pull-up mitigation
and earlier zero-target interpretation of DISABLE. Do not treat a healthy HB,
valid UART frame, successful PL prepare or low PWM as completed recovery/coast proof.

## D05 — Adopt the 1 ms PS executor on main (2026-11-07)

User authorized promotion to main, documentation reconciliation and rebuild/retest
to the existing software/FPGA/ARM-image baseline. The 5 ms profile remains historical
experimentation. Preserve D04's physical-test pause, U0 evidence, pending U1 physical
acceptance and commissioning-first scope. No operational live recovery is implied.

## D06 — Planned Zybo Z7-20 sensor platform (2026-11-07)

Robert selected the Digilent **Zybo Z7-20** as the future Zynq platform, to be
deployed when additional platform sensors are integrated. Its 1 GiB DDR3L is
confirmed in the [Digilent reference manual](https://digilent.com/reference/_media/reference/programmable-logic/zybo-z7/zybo-z7_rm.pdf).
Arty Z7-20 remains the current build and commissioning target. This selection
records the migration direction; no Zybo board target or qualified image exists
in the current build flow.

Migration needs a board-specific PS/DDR configuration, pin/clock constraints,
monitor/motor harness mapping, and matched EDF boot/Linux artifacts. Preserve the
logical controller/ESP32 contracts and 1 ms control loop; verify their physical
mapping and timing on the new board. Added sensor/DDR traffic must be included in
loaded 1 ms/800 us deadline measurements. More PS memory does not increase PL
logic capacity. Sensor selection and PL acquisition/DMA implementation remain
separate integration work. D01 commissioning-first scope, D04's physical-test
pause and the requirement for all daemon clients to use dmotor_client remain.

## D07 — System physical-fault sources and bumper assignment (2026-11-07)

Robert assigns `physical_faults[0]` to **bumper contact**. All four physical-fault
inputs are system-level sources; inputs 1–3 remain reserved/unassigned. Any source
inhibits all motors. The MCP23017 interrupt supplies bumper notification to PL;
PS I2C reads identify the contact location independently of the protection path.
Use active-high polarity at the controller boundary and retain latched protection
through expander interrupt clearing. Explicit recovery remains required.

The current per-channel telemetry storage is retained for compatibility; it does
not imply that source 0 is a motor-0 failure. See the authoritative
[controller source assignments and telemetry mapping](controller_axi.md#system-physical-fault-sources).
Arty inputs remain tied low in the saved BD; Zybo wiring/PS notification and
physical qualification are pending. This decision changes documentation only.

## D08 — Measurement-informed ESP32 monitor cycle (2026-11-08)

At Robert's request, replace the provisional 10 ms monitoring cycle with a
**16 ms target and 25% whole-loop reserve**: 1 ms GPIO/ADC, 10 ms INA, 1 ms
policy/output, 4 ms unused margin. [Evidence, derivation, dependent timing and
current test procedures](ina_bench_timing.md) distinguish measured individual
reads from the unproven full-cycle budget. This is a requirement/documentation
change, followed by the standalone diagnostic/core timing migration on the same
date. Recovery-model timing migration is now implemented; full operational deployment
and assembled timing qualification remain outstanding.
Keep Zynq's 1 ms executor, hardware interfaces, independent protection and
commissioning-first scope. No operational monitor/recovery acceptance is implied.

## D09 — Network deployment with retained SD-image workflow (2026-11-08)

Robert plans to use network connections on Zynq. Future application work should
provide target ARM artifacts and instructions for transfer with `scp` and execution
via SSH, without requiring an SD-image rebuild for each application-only change.
The existing full hardware/EDF/filesystem/WIC build and export procedure remains
supported and maintained for provisioning, complete releases and system changes.
Robert will use that existing procedure for the current deployment. This decision
changes the default deployment guidance, not hardware interfaces or release scope.
Copying a file is not installation or activation: document those steps separately,
including target ABI/runtime dependencies and any required matching system components.
No target hostname, account, SSH keys or automatic deployment are assumed configured.

## D10 — Best-effort motor overload protection and accepted motor-damage risk

Robert accepts motor damage caused by current-monitor detection or shutdown being
too slow, conditional on correctly configured and verified driver ITRIP. Firmware
monitors at the supported bounded cadence and inhibits when its configured
current/stall policy detects a fault; it does not guarantee motor survival or a
motor-damage-prevention deadline. Exhaustive elimination of short-circuit risk is
not claimed. This is an explicit amendment of the relevant acceptance criteria,
not an assertion that all shorts are safe or that every electrical risk is waived.

Motor thermal characterization and proof of shutdown before motor damage are no
longer commissioning release blockers. Correct ITRIP setup/verification remains a
powered-test prerequisite. STOP/HALT, nFAULT/ALERT, monitor liveness, invalid-data
rejection, no unintended restart, and electrical test procedures remain required.
Battery/wiring/driver limits are not silently replaced by the motor-damage waiver.
Gates accept implementation against these adopted requirements, not guaranteed
motor survival. No unperformed test is marked passed and no gate closes solely
because of this decision. D01 commissioning-first scope, the assembled-board
pause, hardware interfaces, dmotor_client ownership and 1 ms PS loop are unchanged.

Retain D08's 16 ms monitor period, <12 ms work and 4 ms reserve initially.
The 25 ms conversion-age check qualifies a snapshot at cycle completion, not a
continuous guarantee that motor current remains non-damaging until the next read.
Remove the separate permit expiration at `oldest_conversion + 25 ms`. A valid
committed decision instead expires at the **next scheduled release +12 ms** if
that cycle does not commit successfully. Any invalid/stale acquisition, hard
fault, bad calibration, policy fault or deadline violation still inhibits and
latches; a new sample cannot clear a fault. No automatic/live recovery is added.

INA supply-current monitoring is distinct from IPROPI motor-current monitoring.
Current limits and persistence times are explicit configuration, not guessed from
the carrier maximum. Sustained high IPROPI current is a conservative stall proxy
when motion evidence is unavailable; optional commanded/no-motion confirmation
requires valid timestamped motion observations. No new encoder/UART interface is
assumed. [Implementation and qualification limits](monitor_policy.md).

## D11 — Current assembled fixture and default Zynq (2026-11-12)

Robert identifies one assembled monitor board, one motor board and a Zybo, and
selects **Zybo Z7-20 as the default Zynq board**. D04's assembly-wait condition
is satisfied for this fixture; inhibited integration can proceed under its test
envelope. This supersedes D06's future-only Zybo deployment description. Arty
remains supported, but its results do not qualify Zybo. Commands explicitly select
Zybo while legacy CLI defaults may remain Arty. The available population is one
motor board, not the four-board system drawn in power-distro.

Robert also confirms that the current Zybo detects ESP32 `hb10`. Record synthetic
HB detection PASS only; loss timing and electrical/operational acceptance remain
open. Commissioning-first scope, dmotor_client ownership, D10's conditional risk
acceptance and unavailable live recovery remain unchanged. No gate is closed or
powered operation approved solely by board availability or this visual result.

## D12 — Driver-first restricted prototype experiment (2026-11-24)

Robert directs prioritizing validation of the fitted motor driver and using the
currently measured motor parameters until further notice. Use **249/1 decoded
counts per output revolution** for motor 0, not the historical 1560 assumption.
The raised vehicle supplies an unloaded-wheel fixture. Other motors are unverified.

Allow a separate, opt-in single-channel commissioning image with synthetic HB and
bounded explicit permit, without claiming sensor-qualified health or operational
ARM/session integration. Default and unselected-channel permits remain LOW.
Retain STOP/HALT/nFAULT0, HB/disconnect/expiry shutdown and deliberate rearm.
The Zynq powered daemon independently limits each drive pulse to one second.

Full sensor policy, persistent recovery, exhaustive timing/failure campaigns,
release qualification and multi-motor/vehicle work are deferred for this experiment.
Use the restricted failure model and checklist in
[the prototype procedure](prototype_motor_driver.md). Actual current limiting,
verified ITRIP and active-output shutdown are still entry measurements. No powered
result or full system gate closure is inferred from this scope decision.

## D13 — Automatic ESP32 bring-up, single Zynq operator terminal (2026-11-25)

Robert rejects manual ESP32 command/window coordination and prioritizes a simple
functional driver-debug setup. Supersede D12's explicit ESP32 permit commands:
continuous 50 Hz HB and periodic status start at boot, independent of USB and
UART diagnostic success; motor 0 permission follows STOP/HALT/nFAULT0 and restores
automatically when clear. Other channels remain OFF for the one-board population.
No sensor-health or operational ARM claim is made. Physical gating and the Zynq
motion/recovery interface remain. Use the existing one-second powered daemon,
backgrounded with telemetry redirected, and one `dmotor-maint` terminal. No new
FPGA or daemon binary is required. Current calibration remains 249/1.

Retain reported ITRIP resistance (R13=6.8 kΩ, total≈9 kΩ, RV1≈2 kΩ), selected
12 V/2.9 A supply, successful status 0x10 recovery and previous bench evidence.
Active-permit electrical behavior, actual current chopping and powered motion
remain to be measured. Full-system gates stay open; manual-window commissioning
is no longer the preferred workflow.
