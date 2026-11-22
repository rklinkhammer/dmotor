# Current system status

Updated **2026-11-21**. **Zybo Z7-20 / 1 GiB is the default Zynq board.**
The available integration fixture is **one assembled monitor board, one assembled
motor board and one Zybo**. The assembly-wait condition has ended for this fixture;
three additional motor boards and full-vehicle qualification are outside its scope.
Arty remains supported; its results are historical evidence, not Zybo acceptance.

**Current bench position:** Step 1 is operator-verified (2026-11-21); proceed to
Step 2 on the final PCBs with one motor board. The UART IO image is installed and
`hb10` succeeds. Step 2 now has a measured 50 Hz/3.3 V HB at the Zybo end,
working `stop`, and a static inhibited channel (PERMIT 0 V, local +5 V 4.97 V,
DRVOFF 4.83 V; HALT 3.3 V and ENABLE inactive). Idle UART and console-level UART/HB coexistence also pass. Natural expiry remains
unconfirmed because the run ends as USB-disconnected. A reproduced pinned-IDF
detector defect has a tested bench-only backport; candidate deployment/retest is
next, with the installed image preserved. See the
[operator report and evidence scope](gates/G2.md#final-pcb-heartbeat-and-static-inhibition-measurements--2026-11-21).

[Bring-up plan](system_bringup_plan.md) · [Current issues and relevant fixes](open_issues.md)
· [Decisions](decisions.md) · [Archived prior status](archive/workspace-reconciliation-2026-11-12/README.md).
Robert Klinkhammer owns gate acceptance with time-separated self-review.
Commissioning remains the first release; no powered-operation approval is inferred.

## Implementation and evidence

| Area | Current evidence | Remaining qualification |
|---|---|---|
| Zybo platform | Saved xc7z020 / 1 GiB design; 33.333333 MHz PS reference correction; full hardware and WIC artifacts exist. Routed setup +2.489 ns / hold +0.015 ns; DRC has ten DSP-pipeline warnings, no errors | Record installed image identity, boot/DDR/Ethernet and controller binding. Successful HB observation does not establish all of these |
| Zybo–ESP32 HB | **2026-11-21:** Zybo-side HB measured 10 ms HIGH / 10 ms LOW, 3.3 V; `stop` works. Earlier detection PASS retained | Natural expiry, loss-to-HALT timing, latch/rearm and image/capture provenance remain open; synthetic HB only |
| Static motor inhibition | **2026-11-21:** HALT 3.3 V, ENABLE inactive, PERMIT 0 V, local +5 V 4.97 V, DRVOFF 4.83 V | Dynamic STOP override, reset/watchdog/rail-loss and recovery remain unmeasured; CPU permit held LOW by diagnostic |
| Zynq architecture | 1 ms PS C++ executor / 800 us PL frame deadline; PL retains encoder capture, PWM and independent protection | Target loaded deadlines and electrical failure responses; live recovery/ARM coordinator remains unavailable |
| ESP32 | UART/U1 and INA diagnostics, physical-health and workload/policy candidates exist; qualified HB is independent of motor permission; candidate physical permits remain hard-inhibited | Configure actual single-board population, calibrate installed sensors, integrate and qualify operational policy/outputs |
| Previous diagnostic evidence | 10,000/10,000 acquisitions and 1,000/1,000 replies, max 8.215 ms; delay/I/O injections and link-loss/reconnection recorded. One-INA long health: one warming + 9,999 good, max 3.905 ms, calculated age bound 20.240 ms | These are the earlier fixture/image results, not assembled motor-board or Zybo qualification. See [G2](gates/G2.md) |
| Power distribution | Complete battery/monitor/Zybo/four-motor design and THT prototype files exist; ERC/netlist/breadboard checks recorded | Converter/fuse/thermal selections and hardware validation pending. Only one motor branch is populated for this bring-up |
| Encoder | Existing externally inhibited utility and historic Arty build validation | Manual shaft count/direction and actual harness/voltage checks on this Zybo/motor board; no new encoder pass recorded |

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
| G2 | Open; earlier subsets plus current PCB HB waveform/commanded stop and static inhibition passed | Current-fixture UART/coexistence, dynamic electrical IO, manual encoder, loss/rearm and image records |
| G3–G5 | Not accepted | Operational monitor, joint admission and fault/timing evidence |
| G6 | Not accepted | Verified ITRIP and accepted preceding one-channel scope before powered commissioning |
| G7 | Not accepted | Matched deployed release identities and accepted gates |
| BV/GV | Deferred | Later vehicle release; no four-wheel or autonomy acceptance inferred |

## Next implementation and validation

Follow the [ordered one-board sequence](system_bringup_plan.md#current-one-board-sequence--2026-11-12):

1. Step 1 fixture inspection/verification is operator-confirmed complete on
   2026-11-21. Retain the fixture/image records; individual hashes and measurements
   were not attached to this update. Keep drive inhibited.
2. Complete assembled-fixture IO validation: UART on PS UART0, HB loss/latch/rearm,
   SW0, STOP/HALT/watchdog/permit outputs, and manual encoder count/direction.
   Preserve the passed HB waveform/stop and static inhibition results. First save
   UART baseline/coexistence results, then identify why HALT is already asserted
   before planning dynamic loss/rearm measurements; do not clear it just for a
   scope edge. See the concrete sequence in Step 2 of the bring-up plan.
3. Validate the actual single INA address and ADC calibration, then implement or
   configure an explicit one-board inhibited workload. Absent boards must not be
   spoofed as healthy or silently removed from a four-board configuration.
4. Complete the operational safety/recovery and measured deadline work for this
   restricted population. Only then enter the existing bounded single-motor powered
   procedure after ITRIP verification and explicit gate acceptance.

D10 accepts motor damage from slow overload monitoring **conditional on verified
ITRIP**. It does not waive STOP/HALT, battery/wiring limits, invalid-data inhibition
or no-unintended-restart requirements. Monitor cadence remains 16 ms, <12 ms work
and >=4 ms reserve. Daemon clients use `dmotor_client`; no automatic/live recovery
is assumed. Four-device timing and multi-motor power interactions remain future
expansion tests, not prerequisites to unrelated inhibited one-board measurements.
