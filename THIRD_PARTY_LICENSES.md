# Wallpaper Bridge 0.3.1

The original Wallpaper Bridge application, Plasma wallpaper, adapter source,
tests and build scripts are free software. You can redistribute and modify
them under the GNU General Public License as published by the Free Software
Foundation, version 2 or (at your option) any later version. There is no
warranty, including for merchantability or fitness for a particular purpose.
See LICENSE for the full terms. Changes are recorded in CHANGELOG.md.
This grant applies to the Bridge files only.

## System components

Bridge uses Qt 6 shared libraries and QML modules from the host, including
Qt Quick, Qt Multimedia and optional Qt WebEngine. Copyright belongs to The Qt Company Ltd. and
other contributors. Licensing varies by module. See the system packages and
https://doc.qt.io/qt-6/licensing.html

Qt WebEngine uses Chromium. The system Qt WebEngine package provides
its own third-party notices and licensing information.
https://doc.qt.io/qt-6/qtwebengine-licensing.html

The desktop wallpaper uses the KDE Plasma 6 scripting, wallpaper, window
system and task manager interfaces supplied by the user's installation.
KDE contributors retain their respective copyrights.
https://kde.org/plasma-desktop/

These projects remain separate system dependencies. The Bridge packages
contain no Qt, KDE, FFmpeg or other external runtime libraries.

## Optional scene playback

Wallpaper Engine Scene Renderer by CaptSilver, based on work by catsout
and other contributors. The KDE plugin credits the original catsout project
and the intermediate RainyPixel fork.
Copyright 2021–2026 catsout, CaptSilver and contributors, per upstream
packaging. Upstream identifies its renderer and plugin as GPL-2.0-only.
The optional local build uses the unmodified renderer at this revision.
https://github.com/CaptSilver/wallpaper-scene-renderer/tree/a7bf0673bfea1c9a9fd235fe4d5c9cbcd70713d1

The KDE plugin itself is not loaded by Bridge.
Upstream license inventory and copyright information
https://github.com/CaptSilver/wallpaper-engine-kde-plugin/blob/33cad4d7369585e2efe967dce1aa3e0f05c6b99c/THIRD_PARTY_LICENSES.md.in
https://github.com/CaptSilver/wallpaper-engine-kde-plugin/blob/33cad4d7369585e2efe967dce1aa3e0f05c6b99c/debian/copyright

The renderer uses Eigen, glslang, SPIRV-Reflect, nlohmann/json,
miniaudio, kissfft, stb_image, VulkanMemoryAllocator, glad,
effolkronium/random, argparse and vog/sha1. Their own terms apply.
The local build collects license texts and header notices beside the
module. The fetched source tree retains the original files and notices.

The renderer and its dependencies are excluded from the Bridge archives.
Keep locally compiled renderer binaries private. Upstream lists the
renderer as GPL-2.0-only and SPIRV-Reflect as Apache-2.0. These terms raise
an unresolved distribution issue for the linked binary. Providing source
and credits alone does not resolve it.
https://www.apache.org/licenses/GPL-compatibility.html

## Steam and Wallpaper Engine

Wallpaper Bridge is independent of Valve and the developers of Wallpaper
Engine. Product names identify compatible software. Their software,
assets and Workshop items remain subject to their own terms and the
rights of their respective creators. No such content is bundled or
licensed by Wallpaper Bridge.
