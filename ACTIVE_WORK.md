# Active work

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
