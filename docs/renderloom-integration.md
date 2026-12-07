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

Later, consider a shared GPU artifact lease and ROI pass only once ownership,
color/format, readiness, retirement and resource budgeting have concrete
contracts and demonstrated net savings. Renderloom currently has revision
and texture reuse infrastructure, not a production shared texture/ROI API.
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
