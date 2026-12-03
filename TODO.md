# TODO

## 1. White flashes in the 3D view — done
- [x] Cause: DirectX 11 shared textures fail under Proton → launcher forces OpenGL
- [x] `fusion360-check` reports the graphics driver

## 2. Boxes outside Fusion — solved by native Wayland
- [x] XWayland issue (same with GE-Proton 10 and 11) → native Wayland is the default now
- [ ] Clean install on GE-Proton11-16: check sign-in in Wayland mode

## 3. Native Wayland
- [ ] Resize / "+" black view: retest with each new GE-Proton release
- [ ] Report the resize bug to GE-Proton (steps, versions, log)

## 4. GNOME-style window frame
- [ ] Wayland: Windows-style title bar is drawn by Wine (GNOME has no server-side decorations) — check for a Wine/GE option
- [ ] Dock grouping: find Fusion's Wayland app id for the menu entry

## 5. Remove Steam: run with umu
- [ ] Build umu (`./configure.sh --user-install && make install`)
- [ ] Fusion from a prefix copy with `umu-run`
- [ ] Fresh install without Steam
- [ ] Switch the launcher to umu; drop Steam from the docs

## 6. Flatpak (after 5)
- [ ] Manifest: umu + launcher + `.desktop` files
- [ ] First run installs Fusion into `~/.var/app/<id>/`
- [ ] Sign-in hand-off into the sandbox
- [ ] NVIDIA GL extension + PRIME variables
- [ ] Publish a `.flatpak` bundle on GitHub releases
