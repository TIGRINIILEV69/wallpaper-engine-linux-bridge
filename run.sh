#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-or-later
set -euo pipefail
root=$(cd "$(dirname "$0")" && pwd)
if [[ ! -x "$root/build/wallpaper-bridge" ]]; then
    cmake -S "$root" -B "$root/build" -DCMAKE_BUILD_TYPE=Release >&2
fi
cmake --build "$root/build" --target wallpaper-bridge --parallel "${JOBS:-4}" >&2
export WALLPAPER_BRIDGE_MODULES="$root/build/local"
exec "$root/build/wallpaper-bridge" "$@"
