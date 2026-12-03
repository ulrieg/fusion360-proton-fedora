# TODO

## 1. White flashes in the 3D view — done
- [x] Cause: DirectX 11 shared textures fail under Proton → launcher forces OpenGL
- [x] `fusion360-check` reports the graphics driver

## 2. Boxes outside Fusion — solved by native Wayland
- [x] XWayland issue (same with GE-Proton 10 and 11) → native Wayland is the default now
- [x] Clean install on GE-Proton11-16; sign-in works in XWayland mode
- [x] Running in native Wayland after sign-in (`fusion360-check` shows the running mode)
- [ ] Watch for GNOME Shell crashes in Wayland mode after sign-in (`coredumpctl list gnome-shell`)
- [ ] If they recur: report to GNOME (mutter) with journal + coredump

## 3. Native Wayland
- [ ] Report the resize / "+" black view to GE-Proton (draft in the chat log; add Fusion version + `PROTON_LOG=1` log)
- [ ] Retest with each new GE-Proton release

## 4. Window frame
- [x] Windows-style title bar + white border in Wayland mode: drawn by Wine, GNOME has no
      server-side decorations → upstream limitation (Wine bugs 56726, 58271); watch those bugs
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
