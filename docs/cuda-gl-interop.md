# Owned texture CUDA interoperability qualification

FrameBridge retains the existing CPU pixel-query and scoped GPU visitor
contracts. The optional Linux test qualifies a CUDA consumer without
mapping or retaining a provider-owned texture. No production CUDA
dependency, runtime settings, or new script API is introduced.

The consumer creates a separate same-size RGBA texture under OBS graphics
ownership. The reusable `gpu-frame-copy.hpp` helper checks the versioned
provider and frame metadata, dimensions, color format and SDR context,
then queues a graphics copy during the existing v1 visitor. It never
retains the borrowed pointer. A false return means the destination is
not eligible for publication, even if a provider already invoked the
visitor. Source lifetime, direct-source/filter topology, device ownership
and destination retirement remain the caller's responsibility.

The hardware fixture registers a synthetic native OBS source exposing
the existing provider proc. It discovers that proc while holding the
source reference, then selects CUDA using cuGLGetDevices on the actual
OBS GL context. It registers only consumer-owned GL textures, never the
source's borrowed texture. It uses the same two registrations and linear
device buffer across three revisions. Each revision queues the owned GL
copy, overwrites the producer, maps the consumer textures, copies through
CUDA device memory and unmaps. The original revision must survive the
producer overwrite. The CPU readback of the final texture is only a test
oracle. Stream synchronization is outside OBS graphics ownership; mapping
and registration may themselves synchronize, so this is not a nonblocking
render-thread implementation.

## Reproduce

Requires matching libobs SDK and runtime, Linux, CUDA toolkit headers,
driver libraries, epoxy and an actual NVIDIA OpenGL context. The default
plugin build does not require CUDA.

```sh
cmake -S . -B build -DBUILD_TESTING=ON \
  -DFRAMEBRIDGE_CUDA_INTEROP_TESTS=ON \
  -DCUDAToolkit_ROOT=/path/to/cuda
cmake --build build --target cuda-gl-test
ctest --test-dir build -V -R '^cuda-gl-owned-copy$'
```

Software GL or absence of a single matching CUDA device exits 77 (CTest
skip). The fixture rejects an invalid ABI, wrong dimensions, aliasing the
producer and a zero sequence. This does not yet qualify a worker-owned
CUDA scheduler, asynchronous slot retirement, resize, device loss, HDR,
real producer plugins or performance at streaming resolutions.

## December 15 local regression

The existing configured build at 9694f3e passed all five software
CTest cases; the CUDA case skipped under Mesa (77). On the same host,
the following separate actual NVIDIA OpenGL run passed in 1.17 seconds:

```sh
__NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia \
  ctest --test-dir build -V -R '^cuda-gl-owned-copy$'
```

The matched device was RTX 2070 SUPER, driver 620.73.04. All three
revisions survived producer overwrite with 3,072 exact RGBA pixels
each. The actual staged production module has no direct CUDA library
dependency (ELF NEEDED inspection). This is separate from the
test executable and any transitive dependencies of the host.
The real inspector startup/restart fixture also passed 17 checks,
but does not exercise a production CUDA consumer.

## Earlier hardware qualification

RTX 2070 SUPER / NVIDIA driver 620.73.04: three 64x48 revisions,
9,216 byte-exact RGBA pixels, using both the existing libobs 32.0.1
SDK/runtime and the installed CUDA-enabled OBS Pro SDK/runtime
(33.0.1-142-g73cbffcf1-modified). Mesa software GL skipped correctly.
This is GPU-resident copying, not zero-copy sharing: explicit GPU copies
remain. The production FrameCapture path remains unchanged.

Renderloom owns shared GPU scheduling and resource budgets. A production
consumer must acquire bounded owned slots without waiting in OBS's render
callback, explicitly retire CUDA work before GL reuse, handle unavailable
or failed interop and preserve the current CPU fallback.
