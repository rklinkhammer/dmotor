# Current project status

Updated 2026-12-07. Goal: a reliable, supervised, low-speed hobby vehicle.
The immediate bottlenecks are hardware bring-up and operational monitor firmware.

| Area | Current state | Next evidence needed |
|---|---|---|
| Motor boards | Rev D: two- and four-layer options, 100 × 83 mm; 3.5 A continuous design target | Assemble one variant/channel, verify power path and loaded temperature |
| Monitor board | Rev B, 100 × 83 mm; shared JST-XH/header footprints and improved assembly spacing | Physical connector fit, assembly and sensor checks |
| Fabrication | Three Gerber ZIPs prepared; saved DRC/ERC/parity and export checks clean | Vendor manufacture and assembled-board checks; files do not prove operation |
| Motor fault | Latest reported VIN 12.3 V, VM about 2.5 V, VDD 3.3 V; PWM present, nFAULT reportedly HIGH, no motion; power-off VM–GND OL | Localize VIN-to-VM loss and compare a known-good carrier; damaged H-bridge remains a hypothesis |
| Motor calibration | Motor 0: 249 decoded counts per gearbox-output revolution | Confirm direction and mapping; verify other motors independently |
| Current limiting | R13 6.8 kΩ + RV1 about 2 kΩ, roughly 9 kΩ total | Measure actual ITRIP regulation; resistance alone does not verify protection |
| Zynq control | Default Zybo Z7-20; 1 ms PS executor, 20 MHz PL encoder/PWM/protection, 800 µs frame deadline | Repeat current-fixture stop, inhibit and powered operation checks |
| ESP32 | Bench diagnostic image plus tested acquisition/policy components exist | Integrate population/calibration, deliberate arm, latched faults and sensor-qualified heartbeat |
| Power distribution | Owner reports series 2S + 2S LiPo → 30 A fuse → switch → DROK B0B6VK97KR 12 V buck-boost (20 A / 240 W rated); shared 12 V feeds motors, monitor and 5 V / 5 A Zynq buck | J10/J11 confirmed disconnected; verify balance-plug pinout and ground reference, record 5 V module/branch protection/returns; check bus stability and regeneration |
| Vehicle motion | Offline mecanum simulation; no live navigation executor | Geometry, wheel/channel mapping, then supervised manual motion |

The automatic ESP32 bench image produces synthetic 50 Hz heartbeat and motor-0
PERMIT from STOP/HALT/nFAULT inputs; it automatically restores PERMIT when those
inputs recover. It is a restricted diagnostic tool, not the operational monitor.
Other channels remain inhibited. Existing D12/D13 bench scope remains distinct
from the planned deliberately armed vehicle firmware.

Earlier motor-0 rotation at p100 and about 300 mA was reported, but the later
no-motion condition above is unresolved. Historical UART/HB/HALT/encoder results
remain useful evidence for their recorded fixture, not qualification of new boards.
The prepared 30-second diagnostic bundle is not proof of what is installed.

Host review on 2026-12-07: dmotor sanitizer build/tests passed 33/33; vehicle-motion
offline tests passed 10/10. No new hardware test, deployment, FPGA or image build
was performed during this review.

<a id="next-implementation-and-validation"></a>

Use the [current next steps](system_bringup_plan.md), [bench notes](../NOTES.md),
[architecture](../DMOTOR_ARCH.md), [decisions](decisions.md) and
[open technical issues](open_issues.md). Fabrication and assembly details live in
[the hardware repository](../../motor-interface-integrated/README.md).
[Checkpoint and historical status](archive/checkpoint-2026-12-07/README.md).

[Current reported power wiring](../../motor-interface-integrated/power-distro/README.md)
supersedes the older distribution schematic as the descriptive baseline. Converter
ratings are reported specifications, not measured installation performance.
