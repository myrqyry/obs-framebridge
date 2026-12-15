# Renderloom cooperation

Source of downstream baseline: upstream 31cad6b. The supplied Sightline
specification is a candidate feature list, not an implementation or upstream
contract. Renderloom checkout inspected at 1bf0b86.

Reuse the existing optional source-scoped revision_v1 contract first, without
a mandatory link dependency. Discover on configuration/source changes,
hold live source identity through use, require an opaque SDR certified
producer, compare generation/revision before and after capture, and invalidate
on source replacement, geometry/settings changes, unknown or zero revision.
Do not infer content freshness from dimensions or cadence. An unchanged
certificate can avoid redundant capture only after a matching snapshot was
successfully mapped and published; preserve ordinary capture when uncertified.
Keep CPU readback and legacy Lua API in FrameBridge. Do not add CPU readback
to Renderloom. Source lifecycle, render context, callback lifetime, and stale
staged result rejection require real libobs tests before enabling reuse.

The implemented optional native-size GPU staging path below uses the scoped
Synapse texture visitor rather than a retained GPU lease. A general shared
GPU artifact lease or ROI pass remains future work: it needs explicit
ownership, color/format, readiness, retirement, resource budgeting and
measured benefit.
No fixed-frame delay guarantees GPU completion; measure stalls and overhead.

Do not add another UI or implement advanced scene automation unless a concrete
workflow benefits. Sight already owns neural vision; Soma owns reasoning.
Existing Lua procedures remain useful independently of both.

## Implemented: direct source revision v1

FrameBridge discovers the optional v1 provider on source/configuration binding.
The current consumer only recognizes direct input sources with no attached
filters, valid nonzero generation/revision, enabled source and ordinary SDR
graphics context without a caller effect. The source reference pins provider
lifetime during each use. Capture is certified only if revision agrees before
and after rendering, topology is unchanged, and the stage successfully maps
and publishes for the current configuration. Unknown or withdrawn providers
capture normally. There is no mandatory Renderloom runtime dependency.

Filter inventory is enumerated outside graphics ownership before reuse and
after a candidate capture. Global filter-add/remove signals advance an atomic
epoch, conservatively invalidating certificates even for unrelated sources.
An arbitrary concurrent graph edit is not a transactional operation in libobs;
the next tick rechecks eligibility, and normal one-tick staged latency remains.
Inventory acquisition may wait on the libobs filter mutex. No lock-free or
zero-stall claim. Attached filters, HDR and graphics-reset qualification remain
outside this revision optimization.

The regression uses a real OBS source and a wire-compatible fixture provider
(not a loaded production Sight/Renderloom provider). It verifies pixel changes,
stable draw suppression, withdrawal, attached-filter fallback, removal,
transient add/remove and before/after revision disagreement. Real production
provider and frontend/Lua acceptance are separate next gates.

## Optional native-size GPU artifact staging

The canonical Synapse GPU frame v1 header is carried byte-identically
in src/gpu_frame_v1.h. Discovery on source identity/configuration
binding is separate from revision certification. A matching opaque
SDR RGBA texture can be borrowed only within the existing graphics
ownership; directly enqueue staging, never retain the texture or
map it inside the provider callback. The existing delayed CPU map
remains. Matching dimensions, context, valid publication metadata,
enabled direct source and unchanged filter topology are required.
Otherwise ordinary capture remains; no resizing, filter bypass or
new GPU resource ownership is implied. A staged borrowed frame is
invalidated if topology changes before mapping.

Software GL and physical NVIDIA fixture: native-size direct stage
avoids all four source draws; full asymmetric pixels match fallback;
malformed metadata, unavailable frame, size mismatch, attached
filter and pending topology mutation behave correctly. Actual
AppBridge provider + this capture implementation: four accepted
native-size visits, no resized visits, real hybrid GPU capture and
all eight A/V markers. AppBridge evidence build/display-timing-0.Pi1tUQ.
No frontend/Lua loaded-module acceptance, measured performance gain,
HDR or cross-device claim.

### Bounded immutable CPU snapshots (2026-12-07)

FrameCapture publishes a complete immutable CPU frame through a short
ownership handoff. Pixel/region/MAE/full-buffer queries pin that frame
and release the handoff mutex before scanning. The graphics lane never
waits for the duration of a reader's image scan. A lazy three-slot pool
reuses capacity; if all slots are pinned, a capture publication is
dropped, leaving the last complete frame. Invalidation rejects old
configuration epochs; a query already in progress may finish reading
its pinned prior frame. No GPU map/readback deadline guarantee.
The retained CPU memory can reach three full frames (about 10.5 MiB at
720p, 94.9 MiB at 4K), with high-water capacity until destruction.
No new script procedure or setting.

Unit tests verify three pinned generations, exhaustion, recovery, stale
epoch rejection, immutable concurrent reads and invalidation. Native
lifecycle covers all pixel query APIs and overflowing signed coordinates;
all five CTests passed, physical borrowed-frame fixture passed.
AppBridge private concurrent-reader benchmark with two real FrameCapture
instances, each 720p/30 Hz, one 30 Hz full-buffer/average/MAE query lane
per instance. Baseline 3a1da17 compared to new snapshots. Both runs
360 accepted borrowed visits, 179/180 visible snapshots per consumer,
8/8 A/V markers and zero rejects. Combined capture p50 1.356 -> 1.043 ms,
p95 4.070 -> 3.120 ms, max 4.997 -> 5.428 ms. Per-call copy-span
p95 1.445 -> 0.688 ms (old includes reader mutex, new copy only).
Median per-call total approximately unchanged (0.499 -> 0.507 ms).
Reader aggregate elapsed time increased 0.737 -> 1.015 s. This
single pair establishes functional concurrent capture and illustrates
the contention tradeoff, not a general speedup or latency guarantee.
Evidence AppBridge build/display-timing-0.ALmbmf and .Vs6u9Q.

## Local inspector and owned CUDA copy

The optional Qt6 inspector consumes the existing shared immutable
CPU snapshot, not a separate GPU capture or CUDA path. Applied
collection-local UUID binding, cadence, freeze and ROI selection
retain the Lua API compatibility boundary. The December 15 native
startup/restart probe passed 17 checks, including pixels, masked
reference, rename and collection restoration.

The opt-in CUDA fixture at 9694f3e separately exercises the scoped
visitor and consumer-owned GL copy with a synthetic OBS provider.
Its three exact revisions pass on NVIDIA; software GL skips.
This does not qualify production Renderloom CUDA scheduling or
real producer integration. See [owned texture qualification](cuda-gl-interop.md).
