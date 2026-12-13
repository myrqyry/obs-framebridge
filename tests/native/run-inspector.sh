#!/usr/bin/env bash
set -euo pipefail
repo="$(cd "$(dirname "$0")/../.." && pwd)"
module="$(realpath "$1")"
root=$(mktemp -d "${TMPDIR:-/tmp}/framebridge-inspector.XXXXXX")
echo "Evidence: $root"
trap 'rc=$?; if [[ $rc == 0 ]]; then rm -rf -- "$root"; else echo "Retained: $root"; fi' EXIT
home="$root/home";cfg="$home/.config/obs-studio"
sys=/usr/lib/x86_64-linux-gnu/obs-plugins
mkdir -p "$root/system" "$cfg/plugins/obs-framebridge/bin/64bit" "$cfg/plugins/obs-framebridge/data" "$cfg/plugins/inspector-probe/bin/64bit"
for mod in image-source obs-filters obs-ffmpeg obs-outputs obs-x264 obs-transitions text-freetype2 rtmp-services linux-pulseaudio; do
  if [[ -f "$sys/$mod.so" ]]; then cp -L "$sys/$mod.so" "$root/system/$mod.so"; fi
done
g++ -std=c++17 -fPIC -shared "$repo/tests/native/inspector-probe.cpp" -o "$cfg/plugins/inspector-probe/bin/64bit/inspector-probe.so" $(pkg-config --cflags --libs Qt6Widgets Qt6Test) -I/usr/include/obs -lobs -lobs-frontend-api
cp "$module" "$cfg/plugins/obs-framebridge/bin/64bit/obs-framebridge.so"
cp -a "$repo/data/." "$cfg/plugins/obs-framebridge/data/"
printf '[General]\nFirstRun=true\n' >"$cfg/user.ini"
unset OBS_PLUGINS_PATH OBS_PLUGINS_DATA_PATH
for phase in initial restart; do
  args=(); expected=13
  if [[ "$phase" == restart ]]; then args+=(FB_RESTART=1); expected=4; fi
  set +e
  timeout 35s xvfb-run -a -s '-screen 0 1600x1000x24' env HOME="$home" XDG_CONFIG_HOME="$home/.config" XDG_CACHE_HOME="$home/.cache" XDG_DATA_HOME="$home/.local/share" LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=2 "${args[@]}" bwrap --bind / / --ro-bind "$root/system" "$sys" -- obs --multi --disable-shutdown-check --no-updater >"$root/$phase.log" 2>&1
  rc=$?
  set -e
  grep 'FBPROBE ' "$root/$phase.log" || true
  echo "$phase EXIT=$rc"
  [[ "$rc" == 0 ]]
  [[ $(grep -c 'FBPROBE .*=[1]$' "$root/$phase.log") == "$expected" ]]
  ! grep -q 'FBPROBE .*=[0]$' "$root/$phase.log"
done
