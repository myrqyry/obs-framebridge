# Active work

## 2026-12-12 — Loupe blueprint: cadence, references, visual inspector

Local downstream only (no competing project or publication). Core:
opt-in 0/every-tick or 1–60 Hz maximum stage cadence, pending map still
next tick, identity validation every tick, idle unbound path skips
graphics. UUID binding for inspector with existing Lua name setters
retained. Immutable reference scale LRU: 32 entries/32 MiB cache
retention, 16 Mi-pixel dimension ceiling, old-generation concurrent
readers retain their snapshots, reload/unload invalidates cache. New
opt-in framebuffer_compare_region_masked (alpha >=128, empty/invalid -1)
does not change legacy RGB MAE. RED compile-time API tests, GREEN actual
libobs cadence, rename/removal/same-name decoy, snapshot pin, cache
lifetime and masked/legacy score tests. Existing GPU revision/visitor
fixtures still pass. CTest 5/5 software GL.
Qt6 optional inspector Docks > FrameBridge: source UUID choice, explicit
Apply, capture size/rate/enabled, live pinned preview, pixel RGB/luma,
drag ROI/clipboard, freeze, visibility gating and mapped-byte/publication/
pool-drop counters. Saved applied settings per scene collection, unknown
payload retained, separate from script overrides. Removed obsolete
unreachable property export, corrected screenshot procedure documentation.
Real loaded OBS32 isolated native probe 17/17 across initial/restart:
dock, actual proc pixels, PNG alpha mask, live status, ROI, rename,
empty new collection and restored settings. First probe held source
references during switch (fixed fixture); second passed all 12 initial
assertions but runner expected 11 (corrected). Final run clean exit both
phases. Scratch staged on Windows, successful directory removed.
No installed runtime modification or upstream push. Current limitations:
single shared capture, full-frame staging, no normalized persisted ROIs,
no saved reference crop, no automatic rules, no async screenshot queue,
no Lua helper/signal bridge, no new hardware performance or other OS
qualification. Next independent watcher registry with bounded cadence/
resource budgets, then GPU ROI staging and visual crop authoring.


Local downstream established from upstream 31cad6b on 2026-12-06.
First fixes: immutable shared ownership for reference image readers across
replacement/unload; explicit link to the canonical OBS frontend API CMake
target, retaining the upstream manual imported target fallback.
RED: regression compile-time ownership contract failed on upstream.
GREEN: real BMP load, replace, unload and retained old/new pixel checks;
1/1 configured CTest passes. Full native Linux module built; ldd -r
resolves libobs and frontend API with no unresolved symbols.
No real OBS module load, Lua, GPU capture, Windows/macOS, live install,
or publication qualified yet.

Next: test source identity and stale staging across selection changes using
real libobs capture, then evaluate optional Renderloom exact revision consumer
on certified producers with before/after checks and ordinary fallback.
See docs/renderloom-integration.md. No changes to Renderloom itself yet.

## Capture identity checkpoint (2026-12-06)

Actual libobs RED: after switching red to blue, get_size still returned
the red frame immediately. GREEN: config epoch invalidates published
pixels synchronously for actual source/size/enabled changes, and rejects
old-stage publication after a concurrent configuration change. Weak source
identity and input dimensions reset pending stages on source replacement,
missing/removed source, and geometry changes. Unchanged settings retain
the snapshot. Native fixture checks red/blue pixels, resize, disable/re-enable,
missing source and same-name replacement both with and without a missing tick.
First strengthened test exposed a startup timing flake; wait for the same
five video frames as production. Final software GL CTest 2/2, repeated
five times without failure; actual RTX 2070 SUPER GL test also passed.
Test calls production FrameCapture directly, not the loaded frontend module
or Lua. No install or push; OBS remains running.

Next: optional exact revision consumer. Inspection confirmed that direct
producer certificates do not certify arbitrary attached filter chains;
obs_source_filter_count alone is not a synchronized topology proof. Use
a lifecycle-safe topology binding and actual fixture before suppressing
capture. Keep normal capture on unknown or changing providers. No Renderloom
changes, no capture speedup or nonblocking GPU map claim.

## Optional direct-source revision consumer (2026-12-06)

RED actual libobs fixture: unchanged certified input still drew on every tick.
GREEN: optional revision v1 discovery on identity/configuration binding;
opaque SDR direct input only, no attached filters, source lifetime pinned,
before/after revision validation, successful map required before reuse.
Ordinary capture resumes on unavailable provider or filter attachment;
global add/remove epoch rejects transient topology edits. Filter inventory
uses public libobs enumeration outside graphics ownership (can still wait).
No shared texture API or mandatory Renderloom dependency.
Software GL CTest 3/3 repeated five times (15/15 executions); physical
RTX 2070 SUPER lifecycle and revision fixtures both pass, zero additional
stable draws, 12 filtered draws in the tested sequence. Native module builds
and resolves all linked symbols. No production provider, loaded frontend
module/Lua, simultaneous graph-edit stress, GPU timing or HDR qualification.
No installed binary changes, publication, or edits to Renderloom.
Next: real Sight producer integration and native frontend/Lua acceptance;
then reduce readback/CPU contention using immutable bounded snapshots.

## Scoped GPU frame consumer (2026-12-07)

RED: four native-size captures still drew the source, no visitor calls.
GREEN: optional canonical Synapse GPU frame visitor stages completed
native-size opaque SDR RGBA directly; exact full pixel match with
ordinary capture; unavailable/malformed/resized/filtered fallback
and staged topology invalidation. 4/4 CTests, RTX 2070 SUPER fixture
passed. Actual AppBridge provider and production FrameCapture code
passed combined isolated hardware test, four native-size visits and
no resized visits. No installed plugin change, no frontend/Lua
acceptance or measured performance claim. See docs/renderloom-integration.md.

## 2026-12-07 — Bounded immutable CPU pixel publication

Three lazy reusable CPU slots; readers pin immutable snapshots and
do full-frame queries outside the ownership mutex. Drop publication
rather than wait for a pinned slot. Epoch and full query semantics
preserved. 5/5 CTests and RTX hardware fixture pass. Concurrent
reader real AppBridge workload passed, paired capture p50/p95
1.356/4.070 -> 1.043/3.120 ms, worst 4.997 -> 5.428 ms, aggregate
reader wall time increased 0.737 -> 1.015 s. No general speedup or
deadline claim. See docs/renderloom-integration.md. Not installed.

## 2026-12-15 — Scoped CUDA texture qualification

Commit `9694f3e`: optional Linux hardware fixture discovers the existing v1 provider on a real synthetic OBS input, validates metadata and queues a copy into consumer-owned texture. Registers only consumer input/output GL textures with matching CUDA device; three revisions reuse registrations and device buffer, producer overwrite isolated, 9,216 exact pixels on both stock SDK/runtime and installed OBS Pro. Mesa software skips (77). Full six CTests pass. Explicit GPU copies and test-only readback/synchronization, not zero-copy/nonblocking or production integrated. No plugin installation/push; next bounded slot retirement and admission in Renderloom, then real producer integration.
