# FrameBridge local downstream

MIT-licensed fork of heiner-palmen/obs-framebridge, preserving its Lua capture,
pixel queries, reference matching and off-air scene snapshot capabilities.
Upstream remote tracks original source; no publication remote yet.

Prefer incremental useful changes over implementing the entire generated
Sightline proposal. Renderloom owns GPU reuse and optional shared analysis
infrastructure; FrameBridge owns CPU readback, pixel matching and script-facing
procedures. Neither may require the other. Do not perform CPU readback in
Renderloom's rendering path or assume a delayed map cannot stall. Preserve
existing script APIs; do not install alongside upstream.

## Current verification boundary

December 15 local downstream at 9694f3e: five software CTests passed,
CUDA skipped on Mesa and passed separately on RTX 2070 SUPER
(9,216 exact pixels). Native inspector startup/restart 17/17.
Production module has no direct CUDA dependency. Stage absolute Linux
install paths with DESTDIR, not --prefix alone. No upstream or
publication push, live installation, or new cross-platform evidence.
Retain the existing active-work qualification note independently.
