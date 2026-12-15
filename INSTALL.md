# Installation

This checkout is a local downstream, not a separate published release.
The download instructions below refer to the original upstream release
archives; they do not install the downstream inspector, cadence and
CUDA qualification work. Do not install both versions together.

## Local downstream staging

Build with the matching libobs/frontend SDK and optional Qt6 Widgets.
On Linux, stage into a fresh scratch directory without elevated privileges:

```sh
stage=$(mktemp -d)
DESTDIR="$stage" cmake --install build
find "$stage" -type f
```

The cache variables OBS_PLUGIN_DESTINATION and OBS_DATA_DESTINATION
default to absolute paths selected for the host. Passing --prefix alone
does not redirect those paths. The December 15 Debian-family stage
contained usr/lib/x86_64-linux-gnu/obs-plugins/obs-framebridge.so and
usr/share/obs/obs-plugins/obs-framebridge/locale/en-US.ini.
Review staged bytes and dependencies, preserve the previous module
and locale, and close OBS before any deliberate replacement.
The isolated native inspector probe does not require installing into
the active OBS configuration. See [verification](README.md#verification).

## Requirements

- OBS Studio **32.0+**
- Windows 10/11 x64 **or** Linux x64

---

## Windows

1. Download `obs-framebridge-win-x64-X.X.X.zip` from the [latest release](https://github.com/heiner-palmen/obs-framebridge/releases/latest)
2. Extract the archive
3. Copy files to your OBS installation:

```
obs-framebridge-win-x64-X.X.X/
  obs-plugins/
    64bit/
      obs-framebridge.dll  →  C:\Program Files\obs-studio\obs-plugins\64bit\
  data/
    obs-plugins/
      obs-framebridge/
        locale/            →  C:\Program Files\obs-studio\data\obs-plugins\obs-framebridge\
```

4. Restart OBS Studio
5. Load any Lua script that calls the `framebuffer_*` procedures

---

## Linux

1. Download `obs-framebridge-linux-x64-X.X.X.tar.gz` from the [latest release](https://github.com/heiner-palmen/obs-framebridge/releases/latest)
2. Extract the archive:

```bash
tar -xzf obs-framebridge-linux-x64-X.X.X.tar.gz
```

3. Copy files:

```bash
# Ubuntu / Debian (x86_64) — most common:
sudo cp obs-framebridge-linux-x64-X.X.X/obs-plugins/64bit/obs-framebridge.so \
    /usr/lib/x86_64-linux-gnu/obs-plugins/

# Arch / Fedora / other distros:
# sudo cp obs-framebridge-linux-x64-X.X.X/obs-plugins/64bit/obs-framebridge.so \
#     /usr/lib/obs-plugins/

sudo cp -r obs-framebridge-linux-x64-X.X.X/data/obs-plugins/obs-framebridge \
    /usr/share/obs/obs-plugins/
```

4. Restart OBS Studio

---

## Verify integrity

Each release includes `.sha256` files. To verify your download:

**Windows (PowerShell):**
```powershell
Get-FileHash obs-framebridge-win-x64-X.X.X.zip -Algorithm SHA256
```
Compare the output with the contents of `obs-framebridge-win-x64-X.X.X.zip.sha256`.

**Linux:**
```bash
sha256sum -c obs-framebridge-linux-x64-X.X.X.tar.gz.sha256
```

---

## Verify the plugin loaded

For the downstream build, after restarting OBS open **Docks → FrameBridge** if the module was built with Qt6 Widgets. Headless builds expose the Lua procedures without a dock. Do not install this downstream build alongside the upstream module (their global procedure names collide).

Alternatively, load the test script from the `test/` folder:

```
test/test_obs-framebridge_loads.lua
```

It will print a confirmation to the OBS script log if the plugin is active.

---

## Uninstall

Close OBS before removing only the files belonging to the installed version. If replacing an earlier module, restore the preserved rollback copy instead of deleting unrelated plugin files. Reopen OBS and verify the intended module.

---

## Building from source

See [README.md](README.md#building) for build instructions.
