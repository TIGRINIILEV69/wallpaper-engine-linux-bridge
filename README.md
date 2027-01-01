<img src="assets/icon.svg" width="64" height="64" alt="">

# Wallpaper Bridge

Browse your local Wallpaper Engine library, preview wallpapers and set a different live wallpaper on each **KDE Plasma 6** display. Steam handles Workshop downloads. You can close Bridge after applying a wallpaper.

**Videos work with the base install.** [Scenes](#scenes) need a separate renderer build. [Web wallpapers](#web-wallpapers) need Qt WebEngine. On other Linux desktops you can browse and preview projects.

## Install on Arch Linux or CachyOS

1. [Download the ZIP](https://github.com/TIGRINIILEV69/wallpaper-engine-linux-bridge/archive/refs/heads/main.zip) and extract it. If GitHub asks you to sign in, use an account with repository access.
2. Open the extracted folder containing `README.md` in Dolphin and press **F4** to open a terminal there.
3. On an up-to-date x86-64 system, run these two commands. Run `makepkg` as your normal user.

```sh
sudo pacman -S --needed base-devel git
makepkg -D packaging/arch -si
```

Choose **qt6-multimedia-ffmpeg** if prompted for a video backend. After the build and tests finish, confirm the package installation. Open **Wallpaper Bridge** from the application menu.

<details>
<summary>Prefer Git for easier updates?</summary>

```sh
sudo pacman -S --needed base-devel git
git clone https://github.com/TIGRINIILEV69/wallpaper-engine-linux-bridge.git
cd wallpaper-engine-linux-bridge
makepkg -D packaging/arch -si
```

</details>

**Other distributions or no system install?** See [Run from source](docs/BUILDING.md#run-from-source).

## Set your first wallpaper

1. Install [Wallpaper Engine](https://store.steampowered.com/app/431960/) in Steam, subscribe to a [Workshop wallpaper](https://steamcommunity.com/app/431960/workshop/) and wait for the download. You can leave the Windows app closed.
2. Open Bridge and press **F5**. If your library is missing, choose **Folders → Add folder** and select the folder **containing** `steamapps`. Native and Flatpak Steam are supported. You can also add a project folder containing `project.json`.
3. Pick a wallpaper and choose **Live preview**. **Space** pauses or resumes and **Esc** closes the preview. Only open projects you trust. Scenes and web projects can run scripts.
4. Choose your display, click **Enable & apply** and confirm. This installs a per-user Plasma component for the current desktop setup. Wait for playback confirmation. Later changes use **Apply wallpaper**.

To undo a change, select the same display on the same KDE activity and click **Restore previous wallpaper**. If Bridge is unavailable, choose **Image** in Plasma's desktop wallpaper settings.

## Scenes

For projects marked **Scene**, install Wallpaper Engine in Steam for its assets and make sure your GPU has a working Vulkan driver. From the Bridge folder on Arch or CachyOS, run the following once.

```sh
sudo pacman -S --needed clang pkgconf vulkan-headers vulkan-icd-loader libglvnd mesa mpv lz4 freetype2 fontconfig libpulse
./tools/build-renderer.sh --install-user
```

The script downloads and compiles [CaptSilver’s renderer](https://github.com/CaptSilver/wallpaper-scene-renderer) locally. This can take several minutes. Press **F5** in Bridge, preview the scene and confirm **Enable & apply** when prompted. No separate KDE wallpaper plugin is needed. Some effects and scripts may differ from Windows.

## Web wallpapers

```sh
sudo pacman -S --needed qt6-webengine
```

Restart Bridge. Choose a trusted, self-contained HTML project up to 32 MiB. The first web wallpaper has its own **Enable & apply** prompt. Pages that need external files, online services or Wallpaper Engine APIs may fail. Apply again after a Workshop update to refresh the local copy.

## Common questions

- **No sound?** Turn off **Mute wallpaper**, raise **Volume** and apply again. The preview slider controls only the preview. **React to system audio** lets supported scenes respond to sounds on your computer.
- **No Apply button or display?** Desktop playback needs a recent Plasma 6 session. Windows application wallpapers and presets are unsupported.
- **Scene build ran out of memory?** Retry with `JOBS=2 ./tools/build-renderer.sh --install-user`. After a driver or library update, rebuild the module and apply again. Log out and back in if Plasma still has the old module loaded.
- **Still image at login?** Bridge covers startup with a saved scene frame or a project preview and fades into the first live frame. See [local files and troubleshooting](docs/BUILDING.md#local-files-and-troubleshooting).

## Update or uninstall

Close Bridge. For a ZIP install, repeat the install steps with a freshly extracted download. From a Git checkout, run `git pull --ff-only` followed by `makepkg -D packaging/arch -fsi`. Reopen Bridge and confirm **Enable & apply** again if prompted.

To uninstall, restore each display and activity first. Then [remove the Plasma components](docs/BUILDING.md#uninstall) and run `sudo pacman -R wallpaper-bridge`.

## Credits and license

Wallpaper Bridge is independent of Valve and the developers of Wallpaper Engine. Thanks to [catsout](https://github.com/catsout/wallpaper-engine-kde-plugin), [RainyPixel](https://github.com/RainyPixel/wallpaper-engine-kde-plugin), [CaptSilver](https://github.com/CaptSilver/wallpaper-engine-kde-plugin) and their contributors for the upstream projects behind scene playback.

Bridge is free software under the [GNU GPL version 2 or later](LICENSE), without warranty. The optional renderer has separate terms. **Keep the compiled scene module private.** The app package excludes it, Steam assets and Workshop content.

[Third-party notices](THIRD_PARTY_LICENSES.md) · [Build, test and package](docs/BUILDING.md) · [Changelog](CHANGELOG.md)
