# Current system status

Updated **2026-11-27**. **Zybo Z7-20 / 1 GiB is the default Zynq board.**
The available integration fixture is **one assembled monitor board, one assembled
motor board and one Zybo**. The assembly-wait condition has ended for this fixture;
three additional motor boards and full-vehicle qualification are outside its scope.
Arty remains supported; its results are historical evidence, not Zybo acceptance.

**Current bench position:** Motor 0 has now turned at `p 100`, with an approximately
300 mA bench-supply reading before it stopped. This is the first reported powered
rotation, not yet a completed driver qualification. Automatic ESP32 bring-up is
running (continuous HB/status and automatic permission); maintenance recovery and
ready state `0x111` have been observed. Motor calibration remains **249 decoded
counts/output revolution** until further notice.

Preserve completed UART/HB, HALT/recovery, SW0/STOP-input, manual encoder and
passive ITRIP checks. R13=6.8 kΩ, TP1–TP2≈9 kΩ and RV1≈2 kΩ are confirmed.
The operator selected 12 V/2.9 A supply settings. Actual current chopping is not
measured. Earlier low-output readings, probing-related ESP32 reset and physical
DRVOFF discrepancies are unresolved; do not record them as repaired.

**Deferred by operator:** install local VIN/GND bulk capacitance using the Pololu
carrier's provided holes and recheck the transition nFAULT glitch. Capacitance is
not yet installed and supply-transient causation is unproven. Continue the next
functional characterization: commanded stop/restart, direction and encoder sign,
then duty/current/speed response. Pulse stopping cause and actual duration still
need confirmation. Full sensor, multi-motor and vehicle qualification remain deferred.

[Bring-up plan](system_bringup_plan.md) · [Current issues and relevant fixes](open_issues.md)
· [Decisions](decisions.md) · [Archived prior status](archive/workspace-reconciliation-2026-11-12/README.md).
Robert Klinkhammer owns gate acceptance with time-separated self-review.
Commissioning remains the first release; no powered-operation approval is inferred.

## Implementation and evidence

| Area | Current evidence | Remaining qualification |
|---|---|---|
| Zybo platform | Saved xc7z020 / 1 GiB design; 33.333333 MHz PS reference correction; full hardware and WIC artifacts exist. Routed setup +2.489 ns / hold +0.015 ns; DRC has ten DSP-pipeline warnings, no errors | Record installed image identity, boot/DDR/Ethernet and controller binding. Successful HB observation does not establish all of these |
| Zybo–ESP32 HB | **2026-11-21:** Zybo-side HB measured 10 ms HIGH / 10 ms LOW, 3.3 V; `stop` works. Earlier detection PASS retained | Expiry and latch/recovery confirmed; measured loss-to-HALT 49 ms. Image/capture provenance remains to be attached; synthetic HB only |
| Static motor inhibition | **2026-11-21:** HALT 3.3 V, ENABLE inactive, PERMIT 0 V, local +5 V 4.97 V, DRVOFF 4.83 V | Recovery and commanded gate response confirmed; Step 7 confirmed at procedure level. Active-permit STOP/DRVOFF response remains unresolved; automatic image now commands permit from physical inputs |
| Zynq architecture | 1 ms PS C++ executor / 800 us PL frame deadline; PL retains encoder capture, PWM and independent protection | Target loaded deadlines and electrical failure responses; live recovery/ARM coordinator remains unavailable |
| ESP32 | Automatic bring-up image running: continuous HB/status, motor-0 permit follows STOP/HALT/nFAULT; separate sensor-policy candidates remain inhibited | Configure actual single-board population, calibrate installed sensors, integrate and qualify operational policy/outputs |
| Previous diagnostic evidence | 10,000/10,000 acquisitions and 1,000/1,000 replies, max 8.215 ms; delay/I/O injections and link-loss/reconnection recorded. One-INA long health: one warming + 9,999 good, max 3.905 ms, calculated age bound 20.240 ms | These are the earlier fixture/image results, not assembled motor-board or Zybo qualification. See [G2](gates/G2.md) |
| Power distribution | Complete battery/monitor/Zybo/four-motor design and THT prototype files exist; ERC/netlist/breadboard checks recorded | Converter/fuse/thermal selections and hardware validation pending. Only one motor branch is populated for this bring-up |
| Encoder | Motor 0 manual counts/direction/channel isolation reported; powered encoder sign still pending; 249 counts/output revolution adopted in runtime config examples (2026-11-24; G2) | Deploy updated config; supply/buffer levels, other motors and optional longer calibration run remain |

## Current Zybo build artifacts

[Audited reports and manifests](evidence/workspace_reconciliation_2026_11_12/README.md)
were copied from existing workspace outputs; this documentation pass ran no build
or hardware test.

- Hardware: `edf-dev/artifacts/zybo-hardware/20261111T014852Z-92f5be46`.
- Image: `edf-dev/artifacts/zybo-z7-20/20261111T021256Z-ee70b3d9`, including
  `sdcard.wic.xz`, `.wic.bmap`, boot/kernel/DTB/rootfs and manifests.
- Software manifest: **0.10.1**, `DMI2/DMB1-schema1/PSF1-1000us`, commit
  `a7ead5e941fd3dbcf1480c1c6efcc4065f2cdab0`, **dirty=true**. Current audited source
  HEAD was `80ef036`; do not substitute its commit identity for the built snapshot.
- The garbled-console source fix and build outputs exist. The operator's current
  HB success confirms an operating signal path; exact installed-image identity
  and a corrected console/DDR acceptance record remain to be attached.

Use `python3 tools/build.py project --platform zybo-z7-20` for project generation;
from EDF use `EDF_DMOTOR_SOURCE=../dmotor ./edf --target zybo-z7-20 build` for the
full hardware/image/WIC path. Explicit selectors are intentional: legacy command
fallbacks may still select Arty. [EDF Zybo workflow](../../edf-dev/docs/zybo.md).
USB console: 115200 8N1, expected `/dev/ttyPS0`; monitor UART: expected
`/dev/ttyPS1`. Verify aliases on the installed image. SCP/SSH application delivery
and the complete SD-image workflow are both maintained.

## Gate status and immediate work

| Gate | Current disposition | Next evidence |
|---|---|---|
| G1a | Open | Cleanup/admission boundary qualification and operational recovery integration; models are not live recovery |
| G1b | Open | One-board wiring/power envelope, STOP/DRVOFF/watchdog and PL-only failure disposition |
| G1c | Open | Actual population/calibration/thresholds, 16 ms workload budget and isolation |
| G1d | Consolidation advanced, not accepted | Current register and archived source snapshots exist; requirement/link review remains |
| G2 | Open; UART/HB, HALT/recovery, static inhibition, SW0/STOP input and motor 0 manual encoder subsets reported | Active-permit STOP override, encoder supply/buffer levels, installed image identities and detailed interruption records |
| G3–G5 | Not accepted | Operational monitor, joint admission and fault/timing evidence |
| G6 | Partial powered evidence: first rotation at p 100, approximately 300 mA | Commanded stop/restart, duration, powered direction/encoder sign and duty response; DRVOFF/chopping and deferred transient follow-up remain open |
| G7 | Not accepted | Matched deployed release identities and accepted gates |
| BV/GV | Deferred | Later vehicle release; no four-wheel or autonomy acceptance inferred |

## Next implementation and validation

Use [the simplified one-terminal driver procedure](prototype_motor_driver.md).
The automatic ESP32 image continuously generates HB and status and permits motor 0
when STOP/HALT/nFAULT0 are clear. No USB or ESP32 commands/windows are required.
Permission restores automatically on input recovery. Full sensor monitoring and
operational ARM remain deferred, not implemented by this bring-up image.

Existing Zynq software accepts powered-mode arguments. Redirecting telemetry restored
maintenance responsiveness; `m 1`, `r`, `s` succeeded with `0x10`. Keep measured
249/1 calibration. No FPGA/daemon rebuild is needed for the automatic image.

Next: retain the successful rotation and test commanded stop/restart, powered
direction/encoder sign and duty response. Bulk-capacitor installation and glitch
retest are deferred by the operator; retain the unresolved physical DRVOFF finding. Passive ITRIP resistance checks passed;
actual current chopping and powered results remain unmeasured. Broader system
qualification stays deferred for this prototype experiment.

D10 accepts motor damage from slow overload monitoring **conditional on verified
ITRIP**. It does not waive STOP/HALT, battery/wiring limits, invalid-data inhibition
or no-unintended-restart requirements. Monitor cadence remains 16 ms, <12 ms work
and >=4 ms reserve. Daemon clients use `dmotor_client`; no automatic/live recovery
is assumed. Four-device timing and multi-motor power interactions remain future
expansion tests, not prerequisites to unrelated inhibited one-board measurements.

## Current powered-pulse update — 2026-11-27

The default powered direct-duty pulse is now 30 seconds in source at the operator's
request. Deploy updated `dmotord` and `dmotor-maint`; no FPGA/ESP32 change is needed.
Earlier one-second test records remain historical. Earlier low-current/0.14 V readings remain unexplained; a later first motor-spin
result at `p 100` and approximately 300 mA is now recorded.

### Latest motor result — 2026-11-27

First rotation reported at `p 100`, approximately 300 mA bench-supply reading before
stopping; nFAULT glitches at a transition. Local VIN bulk capacitance reportedly
missing. See the prototype procedure's latest result. Stop cause, repeatability,
physical DRVOFF response and transient cause remain unconfirmed.

### Matched motor-test software prepared — 2026-11-27

Operator confirms the target has not yet received the 30-second daemon update.
Prepared `build/motor-test-30s.tar.gz`: matched ARM daemon/client, measured 249/1
configuration and one-terminal launcher, with ±100% direct duty and 30-second
pulses. Deployment is required; the source change alone does not alter the target.
No FPGA/ESP32 update is required for these direct-duty tests. STOP/HALT/fault
handling stays active. Velocity mode still needs a separately tuned profile.
