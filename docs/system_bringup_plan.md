# Hobby vehicle next steps

Updated 2026-12-07. Start with reliable supervised low-speed operation. Keep the
[current architecture](../DMOTOR_ARCH.md); no RTL redesign or toolchain migration
is needed to begin. [Current status](system_status.md) separates implemented work
from measured hardware behavior.

## While the new boards are arriving

1. **Checkpoint and consolidate:** preserve revised boards/fabrication, identify
   active documentation, archive superseded plans. See the
   [checkpoint](archive/checkpoint-2026-12-07/README.md).
2. **Complete a minimal operational monitor:** reuse acquisition/policy components;
   configure installed channels and calibration; implement deliberate arm, latched
   STOP/HALT/fault handling, invalid/missing sensor inhibition and sensor-qualified
   heartbeat. Require manual reset/re-arm initially. Keep the automatic diagnostic
   image clearly separate. Seamless distributed recovery can wait.
3. **Prepare assembly and harnesses:** choose one motor board variant for initial
   bring-up; verify connector/socket current ratings, carrier-mounted C9 fit and
   upright INA226 socket fit. Prepare unused-port STOP loopbacks and, if available,
   a known-good carrier for fault isolation.
4. **Measure vehicle geometry:** wheel layout/roller direction, channel mapping,
   loaded wheel radius and encoder direction. Do not assume motor-0 calibration
   applies to every gearbox.

<a id="current-one-board-sequence--2026-11-12"></a>

## When boards arrive

1. Assemble one channel. Check shorts, rails, polarity and inhibit states with a
   current-limited supply before connecting the motor. Resolve the VIN/VM disparity
   with measurements at the carrier; do not assume replacement PCBs cure it.
2. Verify repeatable bounded forward/reverse duty, stop and deliberate restart,
   encoder direction, current measurement and actual current limiting. Check
   installed firmware/configuration identities against the intended test bundle.
3. Establish one-wheel speed control and loaded electrical/thermal behavior within
   the 3.5 A design target; verify STOP and fault response on the actual fixture.
4. Bring up all four wheels raised, then supervised low-speed manual mecanum
   operation. Check fused battery wiring and regenerative bus behavior before
   rolling battery-powered trials. Add simple autonomous behavior afterward.

Physical stop, fusing, battery protection and prevention of unexpected vehicle
restart remain practical requirements. D10's conditional acceptance of motor damage
from slow overload monitoring remains; actual ITRIP regulation still needs checking.
Keep the existing monitor timing contract and PS/PL deadlines.

Defer exhaustive production-style qualification, precision metrology, simultaneous
qualification of both PCB options, extra RTL, new power-distribution PCB and
perception hardware until an observed need justifies them. Deferral is not closure
of [open issues](open_issues.md) or a claim of live recovery support.

[Previous detailed plan](archive/checkpoint-2026-12-07/originals/docs/system_bringup_plan.md)
retains historical gate definitions and test history. Existing detailed electrical
and powered-test procedures remain applicable within their stated scope.
