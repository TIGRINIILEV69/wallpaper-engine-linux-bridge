#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-or-later
# Build the app from the exact source archive that accompanies the package.
set -euo pipefail
cd "$(dirname "$0")/.."
root=$PWD
version=$(sed -n 's/^pkgver=//p' packaging/arch/PKGBUILD)
name=wallpaper-bridge-$version
out=$root/build/packages
mkdir -p "$out"
stage=$(mktemp -d "$root/build/release.XXXXXX")
trap 'rm -rf -- "$stage"' EXIT
source_dir="$stage/$name"
mkdir -p "$source_dir"
# Explicit allowlist. Do not copy previously built modules, dependencies,
# makepkg work directories or local Steam files into the source archive.
files=(.gitignore .clang-format README.md LICENSE LICENSES/glad-0.1.33.txt THIRD_PARTY_LICENSES.md CHANGELOG.md
       docs/BUILDING.md
       CMakeLists.txt run.sh assets/icon.svg packaging/arch/PKGBUILD packaging/*.desktop
       src/*.cpp src/*.h ui/*.qml tests/*.cpp tests/*.sh tools/*.sh
       plasma/metadata.json plasma/web.json plasma/contents/config/*.xml plasma/contents/ui/*.qml
       renderer/CMakeLists.txt renderer/plugin.cpp renderer/qmldir)
for file in "${files[@]}"; do
    [[ -f "$file" && ! -L "$file" ]] || { echo "Invalid source path $file" >&2; exit 1; }
done
cp --parents "${files[@]}" "$source_dir"
archive="$name-source.tar.gz"
tar --sort=name --owner=0 --group=0 --numeric-owner -czf "$stage/$archive" -C "$stage" "$name"
mkdir -p "$stage/rebuild" "$stage/pkg"
tar -xzf "$stage/$archive" -C "$stage/rebuild"
(
    cd "$stage/rebuild/$name/packaging/arch"
    BRIDGE_BASELINE=1 PKGDEST="$stage/pkg" BUILDDIR="$stage" makepkg --force --nosign --check
)
mv "$stage/$archive" "$stage/pkg/"
(
    cd "$stage/pkg"
    # Startup objects from optimized distributions can raise the minimum ISA
    # even with -march=x86-64. Check the final executable, not just the flags.
    bsdtar -xOf wallpaper-bridge-*.pkg.tar.* usr/bin/wallpaper-bridge > "$stage/app"
    notes=$(LC_ALL=C readelf -n "$stage/app")
    if grep -Eq 'ISA needed:.*x86-64-v[234]' <<< "$notes"; then
        echo "This build requires a newer CPU. Use a clean baseline Arch environment for distribution." >&2
        grep 'ISA needed:' <<< "$notes" >&2
    fi
    sha256sum "$archive" wallpaper-bridge-*.pkg.tar.* > SHA256SUMS
    sha256sum -c SHA256SUMS
)
cp "$stage/pkg/"* "$out/"
echo "App, matching source and checksums are in $out"
