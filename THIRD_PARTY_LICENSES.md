# Wallpaper Bridge licensing and credits

Copyright © 2026–2027 TIGRINIILEV69 and Wallpaper Bridge contributors.

The original Bridge application, Plasma components, scene adapter source,
scripts, tests, documentation and SVG artwork are free software. You may
redistribute and modify them under the GNU General Public License as
published by the Free Software Foundation, version 2 or (at your option)
any later version. The SPDX identifier is `GPL-2.0-or-later`.

Bridge comes without any warranty, including the implied warranties of
merchantability and fitness for a particular purpose. See [LICENSE](LICENSE)
for the full terms and [CHANGELOG.md](CHANGELOG.md) for dated changes.
Preserve existing notices, identify changes and their dates, and provide
complete matching source and build scripts alongside distributed binaries.
Third-party license texts, dependencies and user content retain their own terms.

## System dependencies

- [Qt 6](https://doc.qt.io/qt-6/licensing.html) is provided by The Qt Company
  and other contributors. Bridge uses the host's Qt libraries and QML modules,
  including Quick and Multimedia. Licensing varies by module and version.
- [Qt WebEngine](https://doc.qt.io/qt-6/qtwebengine-licensing.html) is optional.
  Its Chromium components have additional third-party terms.
- [KDE Plasma](https://kde.org/plasma-desktop/) and its contributors provide
  the desktop shell, wallpaper, task manager and window system interfaces.
  The optional integration test can also use KWayland.
- Video decoding uses a host Qt Multimedia backend such as FFmpeg.
  The optional renderer also uses system libraries including Vulkan,
  OpenGL, mpv, FreeType, Fontconfig, LZ4 and optionally libpulse.

The Bridge package does not bundle these libraries. Refer to the installed
packages for the licenses of the versions on your system.

## Optional scene module

Bridge's adapter registers the scene viewer from
[CaptSilver's Wallpaper Engine Scene Renderer](https://github.com/CaptSilver/wallpaper-scene-renderer/tree/a7bf0673bfea1c9a9fd235fe4d5c9cbcd70713d1).
The build script fetches that revision and its pinned submodules locally.
It does not install the full KDE plugin. The upstream project acknowledges
[catsout](https://github.com/catsout/wallpaper-engine-kde-plugin) and the
[RainyPixel fork](https://github.com/RainyPixel/wallpaper-engine-kde-plugin).

Copyright 2021–2026 catsout, CaptSilver and contributors, per the
[upstream copyright inventory](https://github.com/CaptSilver/wallpaper-engine-kde-plugin/blob/33cad4d7369585e2efe967dce1aa3e0f05c6b99c/debian/copyright).
Upstream identifies the renderer as `GPL-2.0-only`. See its
[license](https://github.com/CaptSilver/wallpaper-scene-renderer/blob/a7bf0673bfea1c9a9fd235fe4d5c9cbcd70713d1/LICENSE)
and [dependency inventory](https://github.com/CaptSilver/wallpaper-engine-kde-plugin/blob/33cad4d7369585e2efe967dce1aa3e0f05c6b99c/THIRD_PARTY_LICENSES.md.in).

**Keep the linked scene module private.** This build links the GPL-2.0-only
renderer with [SPIRV-Reflect](https://github.com/KhronosGroup/SPIRV-Reflect/blob/62ca825c692334ed758027b908c5aafbbc76243f/LICENSE)
under Apache-2.0. The [Apache Software Foundation's compatibility guidance](https://www.apache.org/licenses/GPL-compatibility.html)
describes the GPLv2 conflict. Bridge's later-version option cannot change
the renderer's terms. Including attribution and source does not resolve
this issue. The Bridge source archive and Arch package exclude the upstream
renderer, its fetched dependencies and the compiled module.

### Notices collected for the local build

The build script writes `NOTICES.txt` beside `libBridgeScene.so`. It includes
the renderer license and notices from the pinned source tree. Consult the
original files there for the precise scope of each license.

| Component | Terms or notice |
| --- | --- |
| Eigen | Primarily MPL-2.0, with additional terms in COPYING.* |
| glslang | Multiple licenses including BSD-3-Clause and Apache-2.0, see LICENSE.txt |
| SPIRV-Reflect | Apache-2.0, Google and contributors |
| nlohmann/json | MIT, Niels Lohmann and contributors |
| miniaudio | Unlicense or MIT, David Reid |
| Kiss FFT | BSD-3-Clause, Mark Borgerding |
| stb_image | MIT or public domain, Sean Barrett and contributors |
| Vulkan Memory Allocator | MIT, Advanced Micro Devices |
| argparse | MIT, Pranav Srinivas Kumar and contributors |
| effolkronium/random | MIT, Illia Polishchuk |
| glad 0.1.33 | [MIT notice](LICENSES/glad-0.1.33.txt) from [David Herberth's generator](https://github.com/Dav1dde/glad/blob/v0.1.33/LICENSE), plus the Khronos platform header notice |
| vog/sha1 | Public domain dedication and credits in sha1.hpp |

## Steam, Wallpaper Engine and Workshop projects

Bridge is independent of Valve and the developers of Wallpaper Engine.
Product names identify compatible software. Steam, Wallpaper Engine, its
assets and Workshop items remain subject to their own terms and the rights
of their respective creators. No such content is bundled or licensed by
Bridge. A local preview, saved scene frame or web copy does not grant
permission to redistribute the original work.
