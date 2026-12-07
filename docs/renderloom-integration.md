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
