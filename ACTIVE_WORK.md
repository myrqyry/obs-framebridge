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
