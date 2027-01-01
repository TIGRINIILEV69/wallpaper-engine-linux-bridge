# Building and maintaining Wallpaper Bridge

[Installation and first wallpaper](../README.md) · [License notices](../THIRD_PARTY_LICENSES.md)

## Run from source

Use a C++20 compiler, CMake 3.22 or newer and Qt 6.7 or newer. Install Qt development files and runtime QML modules for Quick, Quick Controls, Dialogs, Layouts, QML, Concurrent, D-Bus, Multimedia, SVG and Test. Include a display plugin and a Qt Multimedia backend. On Arch and CachyOS the base dependencies are available with this command.

```sh
sudo pacman -S --needed base-devel git cmake qt6-base qt6-declarative qt6-svg qt6-multimedia qt6-multimedia-ffmpeg
```

From the source folder, run `./run.sh`. It builds the app on demand and keeps it in `build/`. To use a development scene module, follow the [scene dependencies](../README.md#scenes), then run `./tools/build-renderer.sh` without `--install-user` and launch with `./run.sh`. The launcher looks under `build/local` first.

Desktop playback requires a Plasma 6 session with the `wallpaper`, `setWallpaper` and `evaluateScript` D-Bus methods. Tested on CachyOS with Plasma 6.8.4, Wayland, Qt 6.12.1 and an NVIDIA RTX 2060. Scene rendering needs the Wallpaper Engine assets, Vulkan and Qt Quick OpenGL interoperability. The renderer script fetches [a specific revision](https://github.com/CaptSilver/wallpaper-scene-renderer/tree/a7bf0673bfea1c9a9fd235fe4d5c9cbcd70713d1) and its submodules into `build/deps`. It can reuse a matching checkout from Bridge 0.1.

## Local files and troubleshooting

These are the default locations. Bridge respects `XDG_CONFIG_HOME`, `XDG_DATA_HOME` and `XDG_CACHE_HOME`.

| Path | Contents |
| --- | --- |
| `~/.config/WallpaperBridge/wallpaper-bridge.conf` | Added folders, preferences and restore points. Keep until you have restored your displays. |
| `~/.local/share/plasma/wallpapers/io.github.wallpaperbridge.*` | Per-user Plasma components. Enabling scenes copies the module and its notices here. |
| `~/.local/share/wallpaper-bridge/modules/BridgeScene` | Optional module installed by `--install-user`. |
| `~/.local/share/wallpaper-bridge/web` | Local copies of applied web projects. Preview copies are temporary. |
| `~/.cache/wallpaper-bridge` | Saved scene frames. These can include clocks or other information drawn by the scene. Clear the relevant image and reapply to refresh it. |

Bridge requests 30 FPS for scenes. **Pause in fullscreen** applies to the covered display. The player runs inside Plasma. The preview runs in a separate process. Web content runs in a sandboxed frame with an off-the-record browser profile and restricted external resources. Desktop hover reaches the page. Clicks and drags stay with Plasma.

For diagnostics, run the commands below from the source folder. For an installed copy, replace `./run.sh` with `wallpaper-bridge`. Review scan output before sharing it because it includes local paths and project names.

```sh
./run.sh --scan
./run.sh --library "/path/to/SteamLibrary"
./run.sh --preview "/path/to/project"
./run.sh --preview "/path/to/project" --unmute --volume 35
```

## Build and test

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
```

The default tests use temporary directories and an offscreen gallery. The optional integration test runs Plasma and KWin on a private session bus with a temporary home and two virtual Wayland outputs. It needs Plasma, KWin, Qt tools, Qt WebEngine, D-Bus and FFmpeg. It checks preview, frame changes, fullscreen behavior, invalid video handling, restore and removal. With KWayland development files present at configure time it also checks pointer movement.

```sh
cmake --build build --target wallpaper-bridge bridge-plasma-smoke --parallel 4
./tests/plasma-smoke.sh
```

By default the test generates a silent video and an animated page. Set `TEST_WEB` to an absolute path to test a trusted web project instead. After building the local scene module, use `TEST_SECONDARY=1 ./tests/plasma-smoke.sh "/path/to/SteamLibrary"` to include the built-in Beach scene on the second display.

## Package for Arch

With the base dependencies installed, run as a regular user from the source folder.

```sh
./tools/package-arch.sh
(cd build/packages && sha256sum -c SHA256SUMS)
```

The script archives the selected Bridge sources, builds from the archive and runs the tests. It requests a baseline x86-64 build and warns if the executable declares a newer CPU requirement. Optimized distributions can supply CPU-specific system files even when the compiler targets generic x86-64.

For redistribution, use a clean baseline Arch build environment and provide the unsigned package, its matching source archive and checksums together. Check the package metadata, including `.BUILDINFO`, for local paths and installed package names before sharing. Only use the files named by the current checksum list. Never upload the entire build directory, local renderer, desktop component directory or Steam content.

## Uninstall

Restore the previous wallpaper on every affected display and activity. Alternatively, switch to **Image** in Plasma first. Run only the commands for the components you enabled.

```sh
# Video and scene playback
kpackagetool6 -t Plasma/Wallpaper -r io.github.wallpaperbridge.desktop
# Web playback
kpackagetool6 -t Plasma/Wallpaper -r io.github.wallpaperbridge.webview
# Legacy web component from 0.3.0
kpackagetool6 -t Plasma/Wallpaper -r io.github.wallpaperbridge.web
```

For a pacman installation, run `sudo pacman -R wallpaper-bridge`. For a source-only installation you can remove the checkout after saving any work. You can now delete unwanted Bridge settings, cache, web copies and the optional module listed above. Removing a folder from the gallery leaves the original projects on disk.
