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
