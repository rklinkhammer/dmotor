# Project checkpoint — 2026-12-07

Historical snapshots; use [current status](../../system_status.md) and the
[current plan](../../system_bringup_plan.md) for priorities.

[Workspace revisions](workspace-checkpoint.json) record all five repositories
before consolidation. Hardware checkpoint `5d86a2d` preserves the revised boards
and fabrication packages. DMOTOR baseline is `87f2575`.
[Manifest](manifest.json) gives SHA-256 hashes for byte-exact documentation snapshots.
`originals/` mirrors the former repository paths; links inside these verbatim
copies are interpreted relative to their original paths, not this archive.

The [EDF patch](edf-hardware-working-change.patch) preserves the pre-existing
hardware configuration change; it was not applied, reverted or committed in EDF.
Vehicle-motion's untracked Vivado output was left untouched and is not a source
checkpoint. Existing evidence, technical contracts, decisions and issue IDs remain
at their stable paths. This cleanup does not close historical qualification gates.

The old bring-up plan and monitor follow-up are historical planning references.
Their unresolved work remains tracked by the current issue register; formal
production-style acceptance is not the next hobby-vehicle milestone.
