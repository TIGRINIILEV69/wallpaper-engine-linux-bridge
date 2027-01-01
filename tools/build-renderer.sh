#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-or-later
# Build the optional scene adapter locally. Never include it in release archives.
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ $# -gt 1 || ( $# -eq 1 && $1 != --install-user ) ]]; then
    echo "Usage: $0 [--install-user]" >&2
    exit 2
fi
revision=a7bf0673bfea1c9a9fd235fe4d5c9cbcd70713d1
source_dir="$PWD/build/deps/scene"
# Reuse a matching checkout from Bridge 0.1.
legacy="$PWD/build/deps/renderer/src/backend_scene"
if [[ -f "$legacy/CMakeLists.txt" && $(git -C "$legacy" rev-parse HEAD) == "$revision" ]]; then
    source_dir=$legacy
fi
if [[ ! -e "$source_dir" ]]; then
    git init -q "$source_dir"
    git -C "$source_dir" remote add origin https://github.com/CaptSilver/wallpaper-scene-renderer.git
fi
if ! git -C "$source_dir" rev-parse --verify HEAD >/dev/null 2>&1; then
    git -C "$source_dir" fetch --depth 1 origin "$revision"
    git -C "$source_dir" checkout --detach "$revision"
fi
if [[ $(git -C "$source_dir" rev-parse HEAD) != "$revision" ]]; then
    echo "Expected renderer revision $revision in $source_dir" >&2
    exit 1
fi
if ! git -C "$source_dir" diff --quiet HEAD --ignore-submodules=all; then
    echo "The renderer checkout has edits. Keep your work and use a clean checkout." >&2
    exit 1
fi
git -C "$source_dir" submodule update --init --depth 1 --jobs 4
export CC=${CC:-clang} CXX=${CXX:-clang++}
cmake -S renderer -B build/scene-adapter -DSCENE_SOURCE="$source_dir" \
      -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$PWD/build/local"
cmake --build build/scene-adapter --parallel "${JOBS:-4}"
cmake --install build/scene-adapter

# Preserve upstream notices in the private module. The build directory
# and user data directory are both outside the archive allowlist.
module="$PWD/build/local/BridgeScene"
glad_license="$PWD/LICENSES/glad-0.1.33.txt"
(
    cd "$source_dir"
    printf 'CaptSilver/wallpaper-scene-renderer %s\n' "$revision"
    printf 'Copyright 2021–2026 catsout, CaptSilver and contributors\n'
    cat LICENSE
    printf '\n--- glad 0.1.33 (https://github.com/Dav1dde/glad/tree/v0.1.33) ---\n'
    cat "$glad_license"
    cd third_party
    for file in Eigen/{LICENSE,COPYING.*} glslang/LICENSE.txt SPIRV-Reflect/LICENSE \
                nlohmann/LICENSE.MIT miniaudio/LICENSE kissfft/{COPYING,LICENSES/BSD-3-Clause}; do
        printf '\n--- %s ---\n' "$file"
        cat "$file"
    done
    for file in SPIRV-Reflect/spirv_reflect.c argparse/argparse.hpp effolkronium/random.hpp \
                glad/include/glad/glad.h glad/include/KHR/khrplatform.h vog/sha1.hpp; do
        printf '\n--- %s ---\n' "$file"
        sed -n '1,/^\*\//p' "$file"
    done
    printf '\n--- vk_mem_alloc.h ---\n'
    head -n 21 vk_mem_alloc.h
    printf '\n--- stb_image.h ---\n'
    sed -n '/^This software is available under 2 licenses/,$p' stb_image.h
) > "$module/NOTICES.txt"
if [[ ${1:-} == --install-user ]]; then
    target="${XDG_DATA_HOME:-$HOME/.local/share}/wallpaper-bridge/modules/BridgeScene"
    install -d "$target"
    install -m 644 "$module"/{libBridgeScene.so,qmldir,NOTICES.txt} "$target/"
    echo "Installed the optional scene module in $target"
fi
echo "For private use only. See THIRD_PARTY_LICENSES.md before distributing any builds."
