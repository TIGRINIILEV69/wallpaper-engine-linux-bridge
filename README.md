<img src="assets/icon.svg" width="64" height="64" alt="">

# Wallpaper Bridge 0.3.1

A Linux gallery and live wallpaper player for projects downloaded through Steam. The app reads local project files, plays videos with Qt Multimedia, displays self-contained web wallpapers with Qt WebEngine and supports an optional native Vulkan scene renderer. Steam manages your purchases, subscriptions and downloads. The Windows application stays closed.

## Start here

From the project directory on a machine with the dependencies below, run the launcher.

```sh
./run.sh
```

1. Install Wallpaper Engine in Steam and let Steam download the wallpapers. Bridge checks both native and Flatpak Steam installations, including additional libraries. For a missing library, open **Folders** and add the directory containing `steamapps`. You can also add a folder of projects or a single project containing `project.json`.
2. Select a video, a trusted scene or a trusted single-file web project. **Live preview** opens a separate window. Press **Space** to pause or resume and **Esc** to close. Gallery covers can be static. If scene support is missing, see [Optional scene support](#optional-scene-support).
3. Choose a display in the sidebar. On first use, select **Enable & apply** and confirm. Web playback has its own component, so the first web project asks separately. This installs the Bridge wallpaper for your account only, then changes that display on the current KDE activity. No administrator access is needed. Later changes use **Apply wallpaper**.
4. Wait for the first frame confirmation. Plasma keeps playing when you close Bridge. **Restore previous wallpaper** brings back the previous wallpaper on that display and activity. You can also select **Image** in Plasma's desktop wallpaper settings.

Bridge starts muted. Set **Volume** from 0 to 100%, turn off **Mute wallpaper**, then open **Live preview** or choose **Apply wallpaper**. The gallery remembers the level. Dragging the slider in the preview adjusts only that window and unmutes it above zero. To change the desktop volume, adjust the gallery slider and apply again. Some wallpapers have no soundtrack. **React to system audio** separately lets compatible scenes respond to sounds playing on your computer. Capture is off by default.

Bridge requests a 30 FPS scene limit. **Pause in fullscreen** applies to the covered display. A separate preview process provides crash isolation. Scenes may contain scripts, and the desktop player runs inside Plasma. Only load projects you trust.

At login, Bridge shows a still while the player starts and fades into the first live frame. For scenes, Bridge saves a frame of the wallpaper alone under `$XDG_CACHE_HOME/wallpaper-bridge` (normally `~/.cache/wallpaper-bridge`). This can include clocks or other information drawn by the scene. Clear the cached image and apply again to refresh it after a Workshop update. Without a saved frame, Bridge uses the local project preview if available.

**Steam Workshop** opens the Workshop in your browser. The gallery watches library directories and manifests. Use **Refresh** after downloads or to detect new modules. **Ctrl+F** focuses search.

## Supported environments

- Desktop playback requires a recent KDE Plasma 6 session exposing the `wallpaper`, `setWallpaper` and `evaluateScript` D-Bus methods. Tests used CachyOS, Plasma 6.8.4, Wayland, Qt 6.12.1 and an NVIDIA RTX 2060.
- Other desktops can use the library and available previews. The Bridge application currently has a native Arch package. Flatpak Steam detection works independently of Bridge packaging.
- Video codec support depends on Qt Multimedia and the host backend. Scene rendering needs the installed Wallpaper Engine assets and a compatible GPU driver. Some effects and scripts may differ. Windows application wallpapers and presets are unsupported.
- A successful startup message confirms that the player received a frame or that a web page reached its animation callbacks. Playback can still fail later. If a wallpaper fails, use Restore or change the wallpaper from Plasma settings.

## Local web wallpapers

Install Qt WebEngine for Qt 6 (`qt6-webengine` on Arch) and restart Bridge. Choose **Live preview** before applying a wallpaper. The player supports self-contained HTML entries up to 32 MiB with inline JavaScript, WebGL and embedded media. Web pages choose their own layout. Projects that load separate files, require network services or depend on Wallpaper Engine APIs may fail or render incompletely.

The player runs scripts in a sandboxed frame with an off-the-record browser profile. A content security policy restricts external resources. Use trusted projects only. Preview uses a temporary copy. Desktop playback uses a local copy under `$XDG_DATA_HOME/wallpaper-bridge/web` to retain the selected version across restarts. Apply again after a Workshop update. The original Steam files are unchanged.

On KDE, moving the pointer across the visible desktop sends hover movement to the web wallpaper on that display. The player leaves desktop clicks and drags to Plasma. Use **Live preview** for direct browser interaction. Movement over other windows is outside the desktop surface.

## Build the app

Use a C++20 compiler, CMake 3.22 or later, Qt 6.7 or later with Quick, Quick Controls, QML, Concurrent, D-Bus, Multimedia, SVG, Test and a display plugin. Install a Qt Multimedia backend for video. On Arch or CachyOS the main dependencies are `base-devel cmake qt6-base qt6-declarative qt6-svg qt6-wayland qt6-multimedia qt6-multimedia-ffmpeg`.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
./run.sh
```

The launcher also builds and updates the app on demand. The following diagnostic commands work from the same directory. Scan output can include private paths and project titles.

```sh
./run.sh --scan
./run.sh --library "/path/to/SteamLibrary"
./run.sh --preview "/path/to/project"
./run.sh --preview "/path/to/project" --unmute --volume 35
```

## Optional scene support

The application package includes the Bridge code for loading a renderer. The native renderer itself is a separate, local build. Its script downloads a [pinned upstream revision](https://github.com/CaptSilver/wallpaper-scene-renderer/tree/a7bf0673bfea1c9a9fd235fe4d5c9cbcd70713d1) and submodules under `build/deps`. It can reuse a matching renderer checkout from 0.1.0. On Arch, install the additional dependencies `git clang pkgconf vulkan-headers vulkan-icd-loader libglvnd mesa mpv lz4 freetype2 fontconfig libpulse` and the Vulkan driver appropriate to your GPU.

For local development, stage the module under `build/local` and use the launcher.

```sh
./tools/build-renderer.sh
./run.sh
```

For the installed application, run `./tools/build-renderer.sh --install-user` from the extracted source directory and refresh the gallery. This also installs the module in `$XDG_DATA_HOME/wallpaper-bridge/modules/BridgeScene`. Enabling desktop playback copies the module and notices into your local Plasma wallpaper. Rebuild after an incompatible library update and confirm **Enable & apply** again. If Plasma has cached the old module, log out and back in. Bridge uses just the scene engine. It does not import the full KDE plugin or change browser security flags.

## Native package and source

Run as a regular user on x86-64 Arch or CachyOS with the app dependencies installed.

```sh
./tools/package-arch.sh
(cd build/packages && sha256sum -c SHA256SUMS)
```

The script uses a clean copy of the archived source, runs the tests through `makepkg`, and places the unsigned package, corresponding source archive and checksums under `build/packages`. To install the app, review the package transaction requested by this command.

```sh
sudo pacman -U ./build/packages/wallpaper-bridge-0.3.1-3-x86_64.pkg.tar.zst
```

Open **Wallpaper Bridge** from the application menu. No third-party wallpaper plugin is required for videos.

## Remove

Restore every changed display and activity first. Then remove the per-user wallpaper with `kpackagetool6 -t Plasma/Wallpaper -r io.github.wallpaperbridge.desktop`. If web playback was enabled, also run `kpackagetool6 -t Plasma/Wallpaper -r io.github.wallpaperbridge.webview`. Systems upgraded from 0.3.0 may also have the original `io.github.wallpaperbridge.web` component. After switching all displays and activities away from it, you can remove it with `kpackagetool6 -t Plasma/Wallpaper -r io.github.wallpaperbridge.web`. Once you have switched away from all web wallpapers, you can delete the local copies under `$XDG_DATA_HOME/wallpaper-bridge/web`. If installed through pacman, remove the app with `sudo pacman -R wallpaper-bridge`. The optional per-user module directory can be removed separately.

By default, `$XDG_DATA_HOME` is `~/.local/share`. The desktop component lives under `plasma/wallpapers/io.github.wallpaperbridge.desktop` there. Added folders, selections and restore points are saved in `$XDG_CONFIG_HOME/WallpaperBridge/wallpaper-bridge.conf`, normally under `~/.config`. Removing a gallery folder leaves the projects on disk.

## Integration tests

The default tests use temporary directories and an offscreen gallery. On Arch with Plasma, KWin, Qt tools, Qt WebEngine, D-Bus and FFmpeg, the optional test below creates a temporary home, private session bus and two virtual Wayland outputs. It checks preview, first-frame reporting, different captured frames, fullscreen behavior, invalid video handling, restore and removal. With KWayland development files present at configure time, the test also verifies pointer tracking at two positions using the virtual compositor. By default it uses a synthetic silent video and an animated HTML page. Set `TEST_WEB` to the absolute path of a trusted web project folder to test that wallpaper instead. With the optional Steam library argument it also plays the trusted built-in Beach scene after a local renderer build.

```sh
cmake --build build --target wallpaper-bridge bridge-plasma-smoke --parallel 4
./tests/plasma-smoke.sh
TEST_SECONDARY=1 ./tests/plasma-smoke.sh "/path/to/SteamLibrary"
```

## License and redistribution

Original Bridge code is offered under [GNU GPL version 2 or later](LICENSE), without warranty. Keep the notices, document changes and provide the complete matching source, including build scripts, alongside any binary you distribute. See [third-party notices](THIRD_PARTY_LICENSES.md) and [changes](CHANGELOG.md).

Keep the optional linked renderer private pending resolution of the upstream GPL-2.0-only and Apache-2.0 compatibility issue. The packaging script excludes the renderer, build caches, Steam files and Workshop content. Share only the intended app artifacts and source. Review third-party terms before changing what is bundled.
