#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-or-later
# Exercise real Plasma with its own HOME, Wayland socket and session bus.
set -euo pipefail
cd "$(dirname "$0")/.."
export TEST_LIBRARY=""
if [[ $# -gt 0 ]]; then
    TEST_LIBRARY=$(realpath "$1")
    test -f "$TEST_LIBRARY/steamapps/common/wallpaper_engine/projects/defaultprojects/beach/project.json"
fi
isolate=$(mktemp -d /tmp/bridge-test.XXXXXX)
echo "$isolate"
mkdir -m 700 "$isolate/runtime" "$isolate/film" "$isolate/broken"
export HOME=$isolate XDG_RUNTIME_DIR=$isolate/runtime XDG_CONFIG_HOME=$isolate/.config XDG_CACHE_HOME=$isolate/.cache XDG_DATA_HOME=$isolate/.local/share XDG_STATE_HOME=$isolate/.local/state
export XDG_DATA_DIRS="/usr/share:/usr/local/share"
unset WALLPAPER_BRIDGE_MODULES
if [[ -n $TEST_LIBRARY ]]; then export WALLPAPER_BRIDGE_MODULES="$PWD/build/local"; fi
if [[ -z ${TEST_WEB:-} ]]; then
    export TEST_WEB="$HOME/web"
    mkdir "$TEST_WEB"
    echo '{"type":"web","file":"index.html"}' > "$TEST_WEB/project.json"
    cat > "$TEST_WEB/index.html" <<'HTML'
<!doctype html><body style="margin:0"><canvas style="width:100vw;height:100vh"></canvas><script>
let pointerX, moved = false;
window.addEventListener("pointermove", e => {
    if (e.isPrimary && e.pointerType === "mouse") pointerX = e.clientX;
});
document.querySelector("canvas").addEventListener("mousemove", e => {
    if (Math.abs(e.clientX - pointerX) < 1 && e.buttons === 0) {
        moved = true;
        document.body.style.backgroundColor = e.clientX < innerWidth / 2 ? "#00ff00" : "#ff0000";
    }
});
function tick(time) {
    if (!moved) document.body.style.backgroundColor = "hsl(" + (time / 10) + " 80% 50%)";
    requestAnimationFrame(tick);
}
requestAnimationFrame(tick);
</script>
HTML
fi
export TEST_APP="${TEST_APP:-$PWD/build/wallpaper-bridge}"
unset DBUS_SESSION_BUS_ADDRESS DISPLAY WAYLAND_DISPLAY SESSION_MANAGER XAUTHORITY KDE_FULL_SESSION XDG_ACTIVATION_TOKEN QML_IMPORT_PATH QML2_IMPORT_PATH QT_WAYLAND_RECONNECT
export QT_QPA_PLATFORM=wayland XDG_SESSION_TYPE=wayland WAYLAND_DISPLAY=wayland-test QT_QPA_PLATFORMTHEME=kde QT_FORCE_STDERR_LOGGING=1
ffmpeg -v error -f lavfi -i testsrc2=size=480x270:rate=24 -t 3 -c:v libx264 -pix_fmt yuv420p -an "$HOME/film/clip.mp4"
echo '{"type":"video","file":"clip.mp4"}' > "$HOME/film/project.json"
cp "$HOME/film/project.json" "$HOME/broken/project.json"
printf 'invalid video' > "$HOME/broken/clip.mp4"
dbus-run-session -- bash -eu <<'SHELL'
kwin_wayland --virtual --output-count 2 --width 1366 --height 830 --no-lockscreen --no-global-shortcuts --no-kactivities --socket wayland-test >"$HOME/kwin.log" 2>&1 &
wm=$!
for i in {1..50}; do test -S "$XDG_RUNTIME_DIR/wayland-test" && break; sleep .1; done
/usr/lib/kactivitymanagerd >"$HOME/activities.log" 2>&1 &
act=$!
plasmashell --no-respawn >"$HOME/plasma.log" 2>&1 &
shell=$!
stop_session() {
    # Let the shell and compositor finish writing settings before removing HOME.
    kill "$shell" "$act" "$wm" 2>/dev/null || true
    wait "$shell" "$act" "$wm" 2>/dev/null || true
}
trap stop_session EXIT
for i in {1..65}; do
 if qdbus6 org.kde.plasmashell /PlasmaShell org.kde.PlasmaShell.wallpaper 1 2>/dev/null | grep -q wallpaperPlugin; then break; fi; sleep .25
done
check_preview() {
    local kind=$1 log="$HOME/$1-preview.log"
    shift
    "$TEST_APP" --preview "$@" >"$log" 2>&1 &
    local viewer=$!
    for i in {1..120}; do
        if grep -q "$kind frame received" "$log"; then break; fi
        if ! kill -0 "$viewer" 2>/dev/null; then break; fi
        sleep .1
    done
    kill "$viewer" 2>/dev/null || true
    wait "$viewer" 2>/dev/null || true
    grep -q "$kind frame received" "$log"
}
check_preview Web "$TEST_WEB"
check_preview Video "$HOME/film"
if [[ -n $TEST_LIBRARY ]]; then
    check_preview Scene "$TEST_LIBRARY/steamapps/common/wallpaper_engine/projects/defaultprojects/beach" --library "$TEST_LIBRARY"
fi
timeout -k 2 80 ./build/bridge-plasma-smoke >"$HOME/smoke.log" 2>&1
tail -n 2 "$HOME/smoke.log"
kpackagetool6 -t Plasma/Wallpaper -r io.github.wallpaperbridge.webview
kpackagetool6 -t Plasma/Wallpaper -r io.github.wallpaperbridge.desktop
test ! -d "$XDG_DATA_HOME/plasma/wallpapers/io.github.wallpaperbridge.desktop"
SHELL
if [[ -z ${KEEP_TEST_HOME:-} ]]; then
    # D-Bus helpers can outlive the private bus and its document portal.
    for i in {1..50}; do
        sleep .1
        mountpoint -q "$XDG_RUNTIME_DIR/doc" && continue
        rm -rf --one-file-system -- "$isolate" 2>/dev/null && break
    done
    if [[ -d "$isolate" ]]; then
        echo "Test session still using $isolate" >&2
        exit 1
    fi
fi
