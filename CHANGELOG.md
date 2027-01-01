# Changes

## 0.3.2 · 2027-01-01

- Show a saved scene frame or local project preview during Plasma startup. Fade into playback when the player is ready and suppress the setup prompt while Plasma restores the wallpaper.
- Simplified installation with makepkg on Arch and CachyOS. Dropped the redundant Qt Wayland compositor dependency on current Arch. The archive builder now warns when the binary declares a newer CPU requirement.
- Clarified the license of the original project and added the glad generator license and SPIRV-Reflect copyright notice to local renderer builds.
- Wait for the temporary document portal to unmount before cleaning up the Plasma integration test.

## 0.3.1-3 · 2026-12-31

- Added a volume slider for video, scene and web wallpapers. The gallery remembers the level. Live Preview has its own volume and mute controls.
- Fixed Live Preview ignoring the gallery mute switch. Command-line previews accept `--volume` together with `--unmute`.
- Disabled the flashing overlay in Winter / anime 4K HDR without modifying the Workshop files.
- Updated the application and launcher to the Fusion WB icon.

## 0.3.1 · 2026-12-30

- Replaced the WE placeholder with the WB monogram in the application, desktop launcher and package.
- Web wallpapers can follow the mouse over the desktop on Plasma. Hover updates are local to the display and leave clicks and drags to the desktop.
- The interactive web player uses a separate KDE component ID so a running desktop can switch from 0.3.0 without losing the previous restore point.

## 0.3.0 · 2026-12-30

- Added preview and Plasma playback for trusted single-file HTML wallpapers using optional Qt WebEngine. The web component shares the original per-display restore point with the scene and video player.
- Restricted web page resources and navigation. Web playback uses a local snapshot and leaves Steam content unchanged.
- Fixed stale playback messages after changing selection and black first frames in animated GIF covers.

## 0.2.0 · 2026-12-30

- Added per-user Plasma desktop playback and first-frame confirmation. Video playback uses Qt Multimedia. The optional native scene adapter uses the unmodified CaptSilver scene engine.
- Added per-display fullscreen pause and tested switching between video and scene players in a temporary two-display Plasma session.
- Added license and dependency information to About and the installed package. The package builder now produces the independent application and its corresponding source. It no longer packages a third-party renderer.

## 0.1.0 · Development build

- Added a Qt gallery, Steam discovery, live preview, and desktop control through a separately installed KDE plugin.
