# Integrated Zynq and ESP32 development and bring-up plan

Updated **2026-11-25** for **Zybo Z7-20 (default), one assembled monitor and one
assembled motor board**. The assembly-wait restriction no longer blocks this
fixture. Arty remains supported but is not the current acceptance platform.
Current UART/HB, HALT/loss/recovery, SW0/STOP input, static inhibition and motor-0
manual encoder results are operator-confirmed. Adopt 249 decoded counts per output
revolution for this motor. Active-permit STOP and powered operation remain unproven.

[Current status](system_status.md) · [Consolidated issues](open_issues.md) ·
[Gate evidence](gates/G2.md) · [Previous plan snapshot](archive/workspace-reconciliation-2026-11-12/README.md).
The B1–B7 gates below retain their acceptance requirements; this sequence applies
them to the available one-channel fixture. Commissioning-first scope, D10's
conditional motor-damage acceptance and unavailable live recovery are unchanged.

## Current one-board sequence — 2026-11-12

**Priority change — 2026-11-24:** Validate the final motor driver first under the
restricted, supervised one-motor procedure below. This narrow experiment may
proceed before full G3–G5 qualification; those gates stay open for the integrated
system. Preserve already reported tests. Step 3 is deferred for this experiment,
not deleted from system acceptance. See D12 in [decisions](decisions.md).

Working motor calibration until further notice: **37GB-520-30F, 249 decoded
counts per gearbox output revolution**, ratio 249/1 in software. Manual forward
currently decreases counts; powered polarity remains to be measured. Do not
restore the older 1560 assumption. Three cycles/motor revolution and about 20.75:1
gearing are inferred, not required to use this output calibration. Advertised
12 V / 360 RPM and nominal 95.25 mm wheel diameter are not measured current or
speed limits; current limit, breakaway duty and operating current remain unknown.

### 1. Record and inspect the available fixture — operator-verified

**2026-11-21:** The operator confirms Step 1 is verified and the fixture is ready
for Step 2. Final PCBs are in use, with one motor board to verify. The UART IO
image is currently installed and `hb10` succeeds. This is an operator report;
individual image hashes and measurement records were not attached to this update.
See the [G2 record](gates/G2.md#final-pcb-fixture-ready-for-step-2--2026-11-21).

- Record Zybo, monitor and motor board revisions, actual ESP32 module, populated
  motor index, INA straps/address, ITRIP/DIAG network and installed bulk/TVS parts.
- Record installed FPGA/driver/software/ESP32 image hashes against the
  [existing Zybo artifact manifests](evidence/workspace_reconciliation_2026_11_12/README.md).
  Preserve the working image before changing it. Do not require a rebuild just to
  gather missing identity or boot evidence.
- Inspect the [battery/power diagram](../../motor-interface-integrated/power-distro/README.md)
  for the actual bench supply: monitor raw supply, Zybo regulated 5V, separate
  MON/FPGA 3V3. Check J10/J11 pin3-only sense wiring, grounds and rail-off backfeed.
  Populate only one motor output branch; unused branches remain disconnected.
- Confirm STOP and maintenance inhibit and keep motor drive disconnected for
  signal/encoder tests. Any logic requiring VM for measurement belongs to a
  separately reviewed current-limited, motor-disconnected electrical step.

Exit: dated fixture/image/continuity record, known inhibited electrical setup and
G1b disposition for those tests. This is not powered-motor approval.

### 2. Complete Zybo + monitor + motor IO validation — next bench work

**Current step as of 2026-11-24.** Fixture (procedure item 1), SW0 (item 5),
and reset/watchdog/supply-interruption procedure (item 7) are operator-confirmed.
UART/HB coexistence and expiry pass after the USB fix. Corrected FPGA deployment
resolved recovery: `r` clears HALT, `!` asserts HALT and disables ENABLE. HB loss
asserts HALT after reported 49 ms; renewed HB alone does not unlatch, explicit `r`
does. J9 STOP input switching works in the complete fixture. Keep these results.
[Evidence and scope](gates/G2.md#current-final-pcb-functional-confirmations--2026-11-22).

**Next work (motor drive disconnected):**

1. Motor 0 manual direction/count/isolation checks support **249 counts per
   output revolution**; see the [calibration record](gates/G2.md#motor-0-encoder-calibration--2026-11-24).
   Deploy the updated 249/1 runtime configuration and complete encoder supply/
   buffer-level evidence. Other motors remain unverified.
2. Plan a separate controlled active-permit STOP override experiment: the present
   UART/HB diagnostic holds CPU permits LOW and cannot establish this proof.
3. Attach current image identities and, for item 7, the individual reset/exit,
   watchdog and rail-loss cases actually exercised, supply arrangement and
   observations. The confirmation is retained; unreported timings or an isolated
   hardware-watchdog response are not inferred from it.

The requirements below remain the Step 2 checklist; completed subcases above do
not need repeating merely to progress to encoder work.

- Keep the current **`hb10` detection PASS**. Use the PCB UART/U1 bench image,
  with `CONFIG_DMOTOR_PREPCB_HB_GPIO3` disabled and expected HB GPIO21. Record the
  boot banner and continuity; a previous breadboard GPIO3 result is not PCB wiring.
- Use [UART/U1 diagnostics](u1_gpio_bench.md) and [UART procedure](uart_bench.md).
  On Zybo the monitor is PS UART0, expected **`/dev/ttyPS1`**, not Arty ttyUL0;
  USB UART1 is the 115200 console, expected ttyPS0. Confirm device-tree aliases,
  no monitor getty and exclusive ownership before opening the port.
- Measure HB waveform, loss detection, latched halt and deliberate rearm. Observe
  SW0 assertion/release, physical STOP/HALT, permit CPU/gate/DRVOFF levels and
  reset/startup behavior; LED color alone is not output-inhibition evidence.
- Exercise supervisor/watchdog and rail-loss cases within G1b's inhibited envelope;
  record partial-population STOP behavior and remaining PL-only failure limitations.
- With externally disconnected drive and the current production `/dev/dmotor0`
  binding, use the inhibited daemon and `dmotor-maint`: start `hb600`, release
  SW0/STOP, ensure bumper LOW, enter `r` once, then `s` before and after manual
  shaft rotation. Leave motors disabled; do not enter `e` or motion commands.
  Do not repeat `r` between count readings because it resets position epochs.
  `dmotor-encoder --externally-inhibited 0` is only for the alternate UIO inspection
  binding; its argument is UIO index 0, not motor channel 0. It is not usable with
  the current production binding, and stopping the daemon does not create UIO.
  Manually turn the shaft; record both directions, counts/output revolution and
  channel isolation. Verify encoder 5V load and buffered FPGA levels first.
  The [October encoder report](../../edf-dev/docs/encoder-platform-validation.md)
  is historical Arty build evidence, not a Zybo measurement or a fixed CPR proof.

Exit: current-fixture UART, HB/loss, STOP/permit and encoder records in G2. Missing
subtests stay open; do not rerun unrelated historical diagnostics as prerequisites.

### 3. Qualify the single-board sensor workload — deferred for driver-only experiment

- Run the inhibited physical-INA health diagnostic on the **actual fitted address**.
  The earlier loose INA was 0x44; design motor0 is 0x40. Confirm rather than assume.
  Follow [monitor diagnostics](monitor_next_steps.md) for exact build profiles.
- Calibrate installed battery ADC and motor IPROPI/shunt channels using known
  references; verify polarity, range, config/identity and conversion freshness.
- Configure or implement an explicit one-board population in the inhibited workload.
  Review existing population/calibration support before modifying it. An expected
  missing sensor must inhibit; absent channels stay disabled, with no fabricated
  healthy samples. Preserve the four-context controller interface.
- Measure actual 16 ms cycles, <12 ms complete work and >=4 ms reserve, including
  ADC/filter/policy traffic. Test missing/invalid/config-mismatched sensor data,
  late reads and stalled workers. Retain D10 snapshot-at-commit/liveness semantics.
- Operational monitor acceptance still requires qualified health and recovery.
  The separate restricted commissioning profile in Step 4 uses explicitly synthetic
  HB and does not claim sensor protection; it is the sole scoped exception here.

Exit: one-board timing/calibration/population evidence, and explicit remaining
G1c/G3 work. Four-device bus loading and simultaneous-motor timing are deferred
expansion tests; one-device repetition cannot close them.

### 4. Automatic ESP32 bring-up, then motor-driver test — current priority

**2026-11-25 change (D13):** Remove ESP32 console coordination. Use the
`automatic_bringup` image: continuous HB, automatic status and motor-0 permission
when STOP/HALT/fault inputs are clear. No `hb600`, `permit60`, USB connection or
ESP32 rearm is required. Permission restores automatically when those inputs clear;
Zynq remains the motion authority. The ordinary bench/timed profiles are historical
alternatives, not steps in the current procedure.

Follow [the simplified one-terminal procedure](prototype_motor_driver.md).

**Latest evidence (2026-11-27):** Automatic image is reporting and the motor turned
at `p 100`; supply reading was approximately 300 mA before stopping. PWM frequency
and commanded duty were reported correct. Stop cause/duration, powered direction,
encoder delta and repeatability remain unrecorded. The operator defers installing
VIN/GND bulk capacitance at the carrier holes and retesting the nFAULT glitch.

1. Deploy the matched `motor-test-30s` daemon/client bundle: the operator is still
   using the original one-second target daemon. The launcher selects ±100% duty
   and 30-second pulses, with no ESP32 command coordination. Retain the existing
   FPGA/automatic ESP32 image and completed recovery/UART/HB/manual encoder checks.
   Use 249/1 calibration.
2. Establish commanded stop (`p 0`, then a separate `!` test) and explicit restart.
   Record physical stopping, not just accepted commands.
3. Verify positive/negative duty produces opposite wheel directions and encoder
   deltas, with complete stop before reversing.
4. Characterize duty versus starting behavior, current and approximate speed;
   record actual elapsed time and the bounded-pulse expiry behavior.
5. Prepare closed-loop velocity tuning only after sign, feedback, stop and duty
   behavior are established. The direct-duty daemon does not accept velocity mode.

Use the [functional sequence and results table](prototype_motor_driver.md#next-functionality--single-motor-characterization).
R13=6.8 kΩ, total ITRIP resistance≈9 kΩ and RV1≈2 kΩ remain confirmed. Missing
bulk capacitance, transition nFAULT, physical DRVOFF response and probing-related
reset are open electrical findings, not reasons to repeat unrelated completed work.

Full sensor policy/calibration, operational ARM/session integration, exhaustive
failure/timing tests, other motors and release qualification remain deferred for
this supervised prototype experiment. Physical STOP/HALT/fault gating remains;
software no longer adds manual permit windows. Continuous HB is not proof of sensor
health. Clearing a physical input can restore ESP32 permission without a console
command; Zynq fault/recovery behavior remains unchanged. First powered rotation is recorded; full G6/system closure is not inferred.

## 1. Objective, boundaries and baseline

Deliver a reproducible system in which Zynq PL controls capture/PWM timing and independent protection, Zynq PS owns
the 1 ms motor executor, intent and application lifecycle, and the ESP32-S3 monitor owns sensor protection,
permits and physical ARM/STOP. Demonstrate safe inhibition and deliberate recovery
under the adopted failure model before expanding to loaded vehicle operation.

The authoritative implementation/evidence matrix is [system_status.md](system_status.md).
[decisions.md](decisions.md) owns active choices; [open_issues.md](open_issues.md)
owns unresolved work. The [reviewed baseline snapshot](archive/pre-system-plan-2026-11-04/docs/system_bringup_plan.md)
retains the prior tables and their revision identity.

First release is commissioning-only; BV/GV follows later. Robert Klinkhammer owns
gate acceptance using time-separated self-review. Technical contracts and gates
remain subject to their explicit acceptance criteria.

## 2. Gate management and evidence

Each gate has designated **roles** below, not a requirement for that many people.
Assign a named accountable owner and reviewer before executing its acceptance tests;
one person may cover multiple subsystem roles. Record which roles each person covers.
For a one-person project, use a separate, time-separated self-review of the recorded
checklist and raw evidence, and disclose that it is not independent review. For G5,
G6 and GV powered qualification, select a named external/second reviewer or explicitly
adopt a documented self-review substitute before testing; an unassigned review mode
leaves the gate open. A second operator is still required wherever the adopted test
procedure requires one; review substitution does not waive operational controls.
The accountable owner records acceptance or rejection and any restrictions. A failed
gate returns to the affected workstream. No automatic advancement.

For each gate record: requirement/issue IDs, exact source revisions and dirty state,
build/toolchain hashes, board/harness revisions, test setup and initial state,
stimulus, expected result and limit, actual measurements, raw evidence location,
pass/fail, reviewer/date and any explicitly accepted restriction. Keep a gate open
if a required measurement, threshold, reviewer or artifact identity is missing.

| Gate | Required result | Primary roles |
|---|---|---|
| G1a | Recovery/admission contract, cleanup proof and shared software interfaces | PS + ESP32 + PL |
| G1b | Electrical/inhibited test envelope and conditional R4 experiment/disposition | Hardware + PL + system |
| G1c | Firmware acquisition/configuration budgets, threshold policy and SDK isolation design | ESP32 + hardware |
| G1d | Documentation ownership, initial traceability matrix and migration rules | Documentation + subsystem reviewers |
| G2 | Documented inhibited electrical/boot/IO bring-up | Hardware + PL/PS + ESP32 |
| G3 | Tested monitor firmware and safe startup behavior | ESP32 + hardware |
| G4 | Joint recovery/admission implementation and adversarial simulation pass | PS + ESP32 + PL |
| G5 | Integrated failure/timing measurements satisfy adopted limits | All subsystem owners + test operator |
| G6 | Bounded powered motor commissioning accepted | Hardware + controls/PS + operator |
| GV | Vehicle planner and loaded vehicle behavior accepted, if full-vehicle scope selected | PS + controls + hardware/operator |
| G7 | Reproducible matched release, deployment/recovery procedure and evidence | Build/release + all subsystem reviewers |

The Step 4/D12 restricted prototype experiment is an explicit exception to the
full integrated qualification dependency chain below. It does not close those gates.

Work may start at specific sub-gates rather than waiting for all of G1:

- G1a unblocks recovery/core state-machine design and B4 simulator/coordinator work.
- G1b unblocks B2 inhibited electrical bring-up and R4 characterization.
- G1a + G1c unblock the complete B3 monitor implementation; G2 is additionally
  required for its target acceptance G3. Early state-machine tests may start at G1a.
- G3 plus completed B4 implementation permits G4 target acceptance; G2/G3/G4 and
  the accepted test limits are prerequisites to G5.
- G5 plus the approved powered procedure permits G6. A commissioning-only release
  follows G6 → G7; a full-vehicle release requires G6 + GV → G7.
- BV requirements/software/simulation may run in parallel once its own entry
  contracts are accepted; loaded vehicle tests wait for G6 and the BV software gate.
- G1d starts immediately with a minimum requirements-to-test matrix. Full archive
  migration proceeds in parallel and must finish before G7, not before B2–B4 coding.
  Relevant acceptance rows and current contracts must exist before each test runs.

Fixture-only inhibited diagnostic images may support G2 before full monitor firmware
exists. They must be distinctly identified and must not grant operational ARM authority.
G1 is a planning group, not an all-or-nothing barrier or a blanket approval to power motors.

## 3. B1 — Resolve outstanding contracts and consolidate documentation

**Entry:** current ordered-board sources, wiring, code and review findings available.

- Adopt/amend recovery v4 as one cross-device contract. Specify output/permit state,
  command admission, cleanup proof, freshness and uncertainty behavior for every
  transition; determine any remaining PL observability/ABI changes explicitly.
- Select a conditional R4 candidate: independent PL-progress supervision or an
  explicitly bounded narrower supported failure model, to be tested before final
  adoption. Distinguish clock stop, reset, unconfigured fabric,
  reconfiguration and power loss. No XDC-only fix or HB-based inference closes R4.
  Identify any required rev-A rework, test fixture, harness change or new board.
- Finish the absolute monitor acquisition budget, timeout/early-abort rules, sensor
  freshness semantics, HB success point and watchdog interaction. Identify normal
  and worst-case I2C/ADC/ISR execution and shared-resource costs.
- Define population mask, mandatory battery taps, calibrated units, integrity/version
  checks, calibration update atomicity, missing-sensor policy and invalid-data
  refusal to arm. Define every protection threshold, persistence, hysteresis,
  startup allowance and source timestamp, including imbalance separately from LVC.
- Review ESP-IDF v6.1 on ESP32-S3 for the actual GPIO/ISR/flash/watchdog requirements.
  The environment pin is settled; firmware SDK suitability and isolation are not.
- Adopt documentation ownership and perform the extraction/link audit in the
  [consolidation plan](documentation_consolidation_plan.md). Separate historical
  implementation status from current decisions before moving files.

**First deliverable:** seed the [requirements-to-test matrix](system_requirements_matrix.md)
with stable IDs, owning contracts, limits/TBD blockers and planned evidence. Expand
it before implementation acceptance; do not leave traceability until archive completion.
Other deliverables are the separately reviewed contracts, candidate R4 test plan,
budget/threshold tables and documentation migration manifest.

**G1a acceptance:** recovery transitions, software interfaces and cleanup proof required
by B3/B4 are adopted or amended; no undefined transition is used in implementation.

**G1b conditional acceptance:** approve only the inhibited test envelope, candidate
R4 disposition and experiments below. U01 remains open; this is not R4 closure.

**G1c acceptance:** acquisition/configuration rules and implementable budgets are
reviewed. Values still TBD explicitly block their affected target/powered tests;
fixture-only development cannot silently choose operational thresholds.

**G1d acceptance:** document owners, extraction rules and initial matrix are reviewed.
Full migration completion is a G7 deliverable and need not block independent coding.

### Conditional R4 decision and rev-A rework triggers

Before G1b, record the candidate failure response, safe test setup, observed signals,
expected outputs/bounds, abort criteria and reviewer for each experiment. In B2,
characterize clock stop (including a frozen active output), core/fabric reset,
unconfigured/reconfigured fabric and each relevant rail-loss/power sequence with
motor drive disconnected. Observe PWM/PH, coast, permits and DRVOFF; account for
measurement changes caused by removing power from the observed driver itself.
In B5, repeat with the implemented monitor, final candidate circuit and matched
software, including simultaneous failures required by the chosen model.

If an in-scope failure leaves drive possible beyond its approved bound, startup
levels are unsafe, or an independent monitor cannot detect the required progress
loss, reopen the candidate decision. Review independent supervision, rev-A rework/
harness changes or a board revision. If the required protection cannot be qualified
on rev A, block that powered scope or adopt an explicit narrower scope with its
excluded failures and rationale before G5. No automatic scope narrowing is allowed.
Repeat affected G2/G3/G4 checks after changes; G5 requires a final measured disposition.
An unchanged output under frozen-clock conditions is not proof of safe inhibition.

## 4. B2 — Bring up boards with motor drive power disconnected

**Entry:** G1b conditional acceptance for wiring/electrical/test scope; known inhibited fixture;
reviewed board revisions and harness drawings. Preserve physical STOP during planned
FPGA reconfiguration; software HALT may disappear when fabric is reconfigured.

- Inspect assembly, polarity, rails and harness continuity against ordered sources.
  Check shared grounds, 3.3 V logic, connector mapping and absence of back-powering.
  J7 has no supply connection; Pmod/motor harnesses are mapped, not straight-through.
- Test physical STOP and permit/DRVOFF paths before relying on firmware. Measure
  safe/inactive levels at boot, reset and power sequencing; record unresolved cases.
- Boot the matched EDF image. Identify kernel, PL capabilities, driver binding,
  UART node and software source hash. Verify Zybo PS UART0 (expected ttyPS1) is enabled and not a console
  or getty; USB console remains on PS UART1 (expected ttyPS0). Check exclusive device ownership/HALT.
- Flash a distinctly identified inhibited ESP32 diagnostic build once available:
  permits initialize low, no arm path. Verify board GPIO map, mandatory battery
  channels, populated motor sensors, I2C addressing, ADC scaling and fault inputs.
- Execute the G1b R4 characterization experiments; record results and reopen the
  candidate disposition where required, without energizing motors.
- Verify encoders manually and synthetic signals with drive disconnected. Check
  direction/count mapping, channel independence, PWM/PH/HB/coast logic and UART
  framing with a scope/logic analyzer. Record encoder sign/count/CPR mapping under
  SYS-19 before using it for commissioning. Internal drive_enable is diagnostic only.

**Deliverables:** board/harness checklist, rail/logic measurements, encoder mapping,
UART loop/exchange evidence, correct software/hardware identities and defect list.

**G2 acceptance:** expected channels and protection wiring verified, no unexplained
energizing path, initial permit-low behavior measured, and all unresolved startup/
PL-failure cases tracked under the G1 failure model. This gate does not authorize motors.

### Bench software to implement before its tests

Use the [bench diagnostic program plan](bench_diagnostic_plan.md) as the concrete
implementation list: first the Zynq Linux UART utility and ESP32-S3 UART-only
image, then inhibited GPIO/HB modes. The dedicated PL clock-stop variant and
isolated core-reset support are later, independent tasks. The UART and GPIO/HB diagnostics now exist and have earlier fixture evidence;
qualify their deployed identities and wiring on the current Zybo fixture.
Full operational ESP32 firmware is not a prerequisite for the UART pair.

For this hobby project, use the [G1b bench record](gates/G1b.md): reference existing
board revisions/drawings, note the actual hookup and save useful logs/captures.
Robert's dated second look at the setup is sufficient; no separate operator,
signature package or duplicate board inventory is required. Missing software
blocks its experiment, not unrelated bench work. Keep motor drive power
disconnected and preserve the meaningful electrical checks.

### Serial link checkpoint

Test the physical Zynq–ESP32 serial connection during **B2/G2**, after G1b
conditional approval of the inhibited wiring/test envelope. Do not wait for full
recovery firmware. G1b is currently open; the inhibited ESP32 diagnostic build
and target evidence must be supplied before this checkpoint can be completed.

1. Keep motor drive power disconnected and physical STOP asserted. Confirm the
   diagnostic ESP32 image initializes permits low and has no ARM path. Verify
   rails, shared ground and 3.3 V signal levels before connecting the harness.
2. Check the reviewed Zybo PS UART0 MIO14/15 harness: Zynq TX to monitor
   J7-5 RX; monitor J7-4 TX to Zynq RX; J7-1/6 ground. J7 carries no supply.
   Verify TX/RX at the actual connector; do not use the old Arty CK_IO wiring
   or the auxiliary PL UART for this connection.
3. Boot the matched PL/kernel/device-tree image. Identify PS UART0 from its
   device-tree binding/alias (expected ttyPS1), not a guessed tty number. Confirm
   115200 8N1 at both ends, no flow control, and no console/getty or competing
   process using that device. Keep the PS console separate.
4. With a bounded diagnostic sender/receiver at each end, send known counted
   patterns in both directions, including 0x7d/0x7e and maximum-size protocol
   frames. Record sent/received counts, mismatches, CRC/framing errors and analyzer
   captures. Separate local loopback from the actual two-board exchange; loopback
   alone does not establish the harness/peer connection. Diagnostic tools must
   not treat traffic or HELLO as permission to arm.
5. Repeat the exchange after each endpoint resets and after UART cable removal
   and reconnection within the approved test envelope. Record image hashes,
   device node, pins, configuration, durations, counts and permit-low observations.
   Stop and resolve unexplained corruption, back-powering or permit transitions.

This checkpoint establishes basic electrical/transport operation. G3/G4 then
qualify the actual monitor/coordinator protocol, durable sessions and recovery;
G5 tests system fault timing and UART-loss/reset behavior. Host codec, replay and
scripted exchange tests are useful prerequisites, but do not replace this physical
test or authorize motor drive power.

## 5. B3 — Implement and qualify ESP32 safety firmware

**Entry:** G1a + G1c for complete firmware implementation; G1a alone permits
early state-machine tests. G2 hardware evidence is required for target acceptance.

- Complete and qualify the existing host-testable safety-core candidate under
  `software/esp32/components/`, with
  explicit time/sample inputs and outputs. Cover BOOT/SAFE/ARM_PENDING/ARMED/FAULT,
  fault latching, recovery epochs, held ARM, STOP and population/calibration rules.
- Implement ESP-IDF board adapters: safe GPIO initialization, sensor acquisition,
  ISR-class inhibit, level polling, bounded scheduling and freshness tracking.
  Stop bus work at the cycle deadline; do not emit HB for late/invalid cycles.
- Integrate the existing monitor schema/CRC vectors through a C-compatible adapter
  or generator output rather than creating a second hand-maintained protocol.
  Finish cause bits, endpoint-session persistence and fault-event representation.
- Implement task/external-watchdog servicing at the defined progress points; test
  failure paths. Audit ISR call/data placement, critical sections and cross-core
  dependencies. Use bounded RAM fault records; prohibit flash/NVS/calibration/
  updates while armed unless separately designed and qualified.
- Add firmware CMake/sdkconfig defaults/partitions, pinned component dependencies,
  version reporting, native tests and CI to the separate ESP-IDF build.

**Deliverables:** monitor firmware, host tests, firmware configuration/calibration
schema and tooling, measured acquisition/ISR/watchdog/startup evidence.

**G3 acceptance (D10 amended):** current/stall monitoring is best-effort with
accepted motor damage from delayed response; no motor-survival deadline proof is
required. Snapshot age is checked at commit and next-cycle liveness independently.
Safe GPIO precedes peripheral/task startup; invalid calibration,
missing required sensors, stale/over-budget cycles and injected stalls produce the
specified permits/HB response. Measured timing satisfies the approved G1 bounds.
Firmware cannot arm merely because it booted or sees heartbeat/UART activity.

## 6. B4 — Complete PS–ESP32 recovery and application admission

**Entry:** G1a protocol/cleanup contract; monitor simulator available. G3 is
required for final target acceptance; software work can run alongside B3.

- Implement persistent endpoint session allocation and explicit discovery/pairing/
  re-pairing; handle allocator failure and identifier exhaustion without reuse.
- Add PS recovery admission hold to the daemon/runtime. Discard stale queued intent,
  establish verified disabled/reset/drained PL state and a fresh session, then
  build attestation from proof, not unconditional success flags.
- Execute the acyclic cleanup → exchange → physical ARM/query sequence. Release
  HALT only at the specified contract step while motion admission remains held;
  holding the coast line throughout would recreate the recovery deadlock.
- Bind every exchange to peer sessions, recovery epoch, transaction and sequence.
  Handle duplicates, changed-content duplicates, stale/reordered traffic and new
  faults between messages. Resolve lost COMMIT_ACK through bounded state queries;
  never infer SAFE versus ARMED from an absent reply.
- Open admission only after a fresh matching ARMED query and explicit recovery
  completion. Reconnect, monitor reset, old ARM presses or healthy HB never replay
  previous targets. Initial boot arming also requires the exchange.
- Integrate monitor UART into the daemon with bounded work and independent deadlines.
  Preserve the client library boundary; version daemon/client interfaces together
  if recovery status or commands need new fields. Existing `prepare()` is PL-only
  until this work explicitly replaces its semantics.
- Replace blocking executor diagnostics with bounded enqueue/drop accounting and
  separate draining; process protective deadlines before optional reporting.

**Deliverables:** PS coordinator, ESP32 peer, shared deterministic simulator,
updated typed client/status API where required, runtime and protocol tests.

**G4 acceptance:** both boot orders; reset shorter than HB timeout; held ARM;
new faults in every state and between messages; lost ACK; stale/replayed/mutated
frames; sequence/session exhaustion; UART disconnect; queued intent during hold;
and failed cleanup all satisfy the contract. No automatic restart or circular wait.

## 7. B5 — Qualify integrated faults and timing, still inhibited

**Entry:** G2–G4 accepted; instrumentation and test firmware identified; R4 test
implementation or adopted restriction explicitly available.

- Observe PWM/PH, COAST_REQ, physical permits and driver DRVOFF together. Measure
  PS HALT, independent DISABLE, controlled STOP, monitor ISR faults, sensor timeout,
  HB expiry and watchdog paths separately. Do not substitute GPIO readback for scope.
- Reset/stall PS and ESP32 separately, disconnect/corrupt UART, suppress or distort
  HB, break/hold I2C, remove expected sensors and corrupt calibration. Verify no
  stale drive on recovery and no reset required merely to make a failed test pass.
- Test PL clock loss, fabric/core reset, reconfiguration and rail loss separately
  with synthetic/no-power outputs. Record the behavior of frozen active signals
  as well as undriven signals under the adopted R4 design/failure model.
- Exercise unread stdout, slow storage, CPU load and client flood. Measure executor
  gaps, permit-clear/HALT latency, admission hold, lease expiry and maximum output
  duration. The nominal 30-second software pulse is not a measured hard bound.
- Record recurring errors and recovery repetitions, not just one successful boot.
- Review and update the existing [powered-commissioning procedure](../software/linux/powered-commissioning.md)
  for this integrated system. Its location is `software/linux/`, not `docs/`.
  Record physical-STOP access and pre-test check, battery isolation/connection/
  disconnection and fault handling, current protection, restrained mechanical setup,
  operator/spotter duties, bystander exclusion, abort criteria and post-test safe
  state. Validate the setup without drive power; obtain named procedure approval
  before any B6 test. Existing procedure text alone is not integrated approval.

**Deliverables:** fault-injection matrix, traces, worst-case timing report and
closed/accepted issue dispositions linked to exact software and board revisions,
and a reviewed integrated powered-test procedure as the B6 entry deliverable.

**G5 acceptance (D10 amended):** adopted software limits are measured; a
guaranteed motor-damage-prevention deadline is not required. STOP/HALT, watchdog,
invalid-data and other retained fault-response bounds still apply. Every required fault reaches the specified inhibited state within
its approved bound and recovers only through the approved sequence. Any missed
bound, unexplained permit restoration or unsupported failure class blocks the
corresponding powered scope. No unrestricted powered acceptance with R4 unresolved.

## 8. B6 — Commission powered motor operation

**Entry:** G5 for the intended operating scope; reviewed current limits, mechanical
setup, physical STOP access, motor/driver ratings and validated configuration;
approved integrated [powered procedure](../software/linux/powered-commissioning.md)
from B5, with operator/battery/bystander controls and review mode assigned.

1. Begin with bounded single-motor direct duty under that approved powered procedure.
   Confirm direction, current, fault response and measured pulse/inhibit limits.
2. Commission closed-loop velocity per motor: CPR, gains, acquisition, settling,
   zero-speed behavior, STOP deadlines and current/stall policy. Save calibration
   and configuration identity; do not weaken sensor protection to achieve a pass.
3. Expand to simultaneous channels, load changes and selected STOP/disable while
   peers run; verify supply interactions, global faults and global rearm effects.

**Deliverables:** motor profiles, measured single-/multi-motor commissioning records
and the accepted motor operating envelope.

**G6 acceptance (D10 amended):** verify ITRIP and record the accepted motor-damage
risk from monitoring latency; motor thermal-survival proof is not a blocker.
Each power/load expansion has its own passing record and meets
approved motor requirements. G6 does not accept vehicle planning or loaded vehicle
behavior. A commissioning-only release may proceed to G7 with that restriction.

### BV — Separate vehicle-development workstream (subsequent vehicle release)

**Architecture exploration:** active at Robert's request while board testing is
deferred; see the [autonomy proposal](autonomous_motion_architecture.md). This does
not change the commissioning-first release or authorize implementation against
unreviewed motion contracts.

**Implementation entry:** vehicle-development scope selected; G1a admission contract and reviewed BV
requirements for coordinate frames, command/queue ownership, localization freshness,
planner-stall behavior, wheel geometry and measurable completion/error limits.
Software and simulation may start before G6; no loaded vehicle acceptance occurs early.

- Design and implement trajectory/position/dwell, kinematics/odometry and external
  pose handling as a separate PS deliverable with explicit command state and deadlines.
- Use `dmotor_client` for all daemon calls; evolve daemon/client schemas together
  where needed. Do not use the commissioning lease as an unreviewed product policy.
- Test queues, cancellation, admission hold, stale pose, planner stall and recovery
  in simulation. Define distance/heading/overshoot/settling limits before tests.
- Record a software-readiness review before powered vehicle work. Then, after G6,
  qualify loaded motion, localization/communications loss, stopping and deliberate
  recovery under a vehicle-specific approved extension of the powered procedure.

**Deliverables:** planner interfaces/design, implementation, simulation suite,
software-readiness review and loaded vehicle acceptance evidence.

**GV acceptance:** reviewed vehicle requirements and measured loaded behavior pass;
all G6 prerequisites and the vehicle test procedure remain satisfied. GV is required
for a full-vehicle G7 release. If commissioning-only is selected, mark BV/GV explicitly
out of release scope and retain U08 as deferred, not resolved.

## 9. B7 — Release, deployment and maintenance qualification

**Entry:** G1a–G1d and G2–G6 accepted, with the final G5 R4 disposition recorded;
GV is additionally required for a full-vehicle release. G1d acceptance covers the
initial mapping and migration rules, not completed migration. Remaining archive
migration is a B7 work item and must finish before G7 acceptance. No unresolved
issue is silently excluded from the release scope.

- Build matched PL/XSA/device tree, ARM kernel/driver/daemon/client packages and
  ESP32 firmware from recorded revisions. Re-run native and target tests; include
  client SDK packaging and monitor wire compatibility checks.
- Record dmotor/edf-dev/esp32-dev/hardware revisions, image/toolchain digests, PL ABI
  and capabilities, source hashes, ESP-IDF/config/partition identities, protocol,
  board/harness revisions and calibration generation. Produce checksummed artifacts.
- Reproduce deployment on a clean system; test boot ordering, permissions, service
  lifecycle, missing/incompatible components, restart and ownership loss. Boot
  must leave outputs inhibited, without automatically preparing or enabling motion.
- Define inhibited update/rollback, FPGA reconfiguration with physical STOP held,
  calibration migration/refusal, log retrieval and recovery from interrupted updates.
  Rollback must preserve protocol compatibility and session-freshness guarantees.
- Complete the documentation migration and its requirement/issue mapping, link and
  staged-input checks under G1d/U10; verify that the current index leads to the
  accepted release documents and historical evidence remains traceable.
- Archive released artifacts/evidence, current restrictions and reviewer acceptance;
  freeze released interfaces and document any subsequent migration explicitly.

**G7 acceptance:** another operator can reproduce, identify, deploy and recover the
matched release from the published procedure. All acceptance records are attached;
remaining restrictions are explicit, and documentation migration has passed its
acceptance checks. Build success alone is not a gate sign-off.

The Zynq build entry point remains:

```sh
cd ~/workspace/edf-dev
EDF_DMOTOR_SOURCE=../dmotor ./edf --target arty-z7-20 build
```

This builds artifacts; it neither completes ESP32 firmware nor qualifies or arms
the physical system. ESP32 firmware is built separately through `esp32-dev` once
its application exists in dmotor. Keep detailed commands in the owning build guides.

## 10. Unresolved issue register for review

The current [U01–U11 issue register](open_issues.md) is maintained separately.
Its owner/disposition updates must not be duplicated in this plan.

## 11. Review decisions and first execution slice

Reviewers should explicitly disposition:

- Confirm the execution baseline; first-release scope is now commissioning-only (D01).
- G1a–G1d assignments and the conditional R4 candidate/experiments/rework triggers.
- Recovery v4 semantics, required proof/ABI, timing/threshold owners and gate limits.
- The archive/current-document split and migration inventory.
- Robert Klinkhammer is the named gate owner/reviewer (D02); assign operational
  duties, board availability and instrumentation, and approve the integrated powered procedure.

After adoption, produce the initial traceability rows and assign G1a–G1d owners.
Close each applicable sub-gate independently: start inhibited B2 characterization
at G1b, recovery simulation at G1a, and complete monitor implementation at G1a/G1c.
Run archive extraction in parallel; do not let a wholesale documentation move stall
software development or postpone traceability. If full-vehicle is selected, schedule
BV independently and require GV before its release. Do not rewrite completed PL
integration or create a second firmware/protocol implementation.

Unaccepted contracts and gate criteria remain reviewable proposals even when committed. Record review comments
against their commit hashes; a commit establishes identity, not gate approval.
