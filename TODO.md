# TODO

## 1. White flashes in the 3D view — done
- [x] Cause: DirectX 11 shared textures fail under Proton → launcher forces OpenGL
- [x] `fusion360-check` reports the graphics driver
- [ ] Test: launcher adds the OpenGL line on a fresh install (no Preferences click)

## 2. Boxes outside Fusion — solved by native Wayland
- [x] XWayland issue (same with GE-Proton 10 and 11) → native Wayland is the default now
- [x] Clean install on GE-Proton11-16; sign-in works in XWayland mode
- [x] Running in native Wayland after sign-in (`fusion360-check` shows the running mode)
- [x] Launcher: first start automatically in XWayland; sign-in links follow the running mode
- [x] Wayland sign-in under umu: still crashes GNOME Shell — cause is Mesa's Intel driver
      (`iris_nir_analyze_ubo_ranges`, Mesa 26.2.7) → keep the XWayland first start
- [ ] Report to Mesa (Fedora Problem Reporting or gitlab.freedesktop.org/mesa/mesa)
- [ ] Retest the Wayland sign-in once Fedora ships Mesa 26.3

## 3. Native Wayland
- [ ] Report the resize / "+" black view to GE-Proton (draft in the chat log; add Fusion version + `PROTON_LOG=1` log)
- [ ] Retest with each new GE-Proton release

## 4. Window frame
- [x] Windows-style title bar + white border in Wayland mode: drawn by Wine, GNOME has no
      server-side decorations → upstream limitation (Wine bugs 56726, 58271); watch those bugs
- [ ] Dock grouping: find Fusion's Wayland app id for the menu entry

## 5. Remove Steam: run with umu (branch `umu`)
- [x] Build umu 1.4.4 (`--user-install`), steamrt4 runtime downloaded
- [x] Fusion from a prefix copy with `umu-run`: same as direct Proton
- [x] Launcher uses `umu-run` (`--winetricks` added, `LD_LIBRARY_PATH` cleared)
- [x] Fresh install without Steam: `umu-run` the Client Downloader into `~/.local/share/fusion360`
- [x] Fixes found on the way: search from `pfx/drive_c`, `PROTON_VERB=runinprefix` for sign-in, `PATH` + `launch.log`
- [x] Drop Steam from the docs and prerequisites
- [ ] Merge `umu` into `main`
- [ ] Optional: `sudo dnf remove steam`

## 6. Flatpak (after 5)
- [ ] Manifest: umu + launcher + `.desktop` files
- [ ] First run installs Fusion into `~/.var/app/<id>/`
- [ ] Sign-in hand-off into the sandbox: export a `.desktop` with `MimeType=x-scheme-handler/adsk;x-scheme-handler/adskidmgr;`
      that runs the Flatpak with `%u` (known weak spot: Bottles issue #460)
- [ ] Keep both `--socket=wayland` and `--socket=fallback-x11` so the first-start XWayland fallback works
- [ ] NVIDIA GL extension + PRIME variables
- [ ] Publish a `.flatpak` bundle on GitHub releases

## 7. Clipped text
- [x] Fonts (corefonts, Selawik for Segoe UI): no change; Qt GDI engine: no change
- [x] Qt FreeType engine (launcher default): fixes the bold tooltip titles
- [ ] Some O/T still clipped with FreeType; retest with new GE-Proton releases (Wine DirectWrite)
