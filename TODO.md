# TODO

## 1. White flashes in the 3D view
- [x] Not the GPU (also flashes on Intel), not the navigation bar
- [x] Cause: DirectX 11 shared textures fail under Proton → **use OpenGL** (flashes stopped)
- [x] Launcher forces OpenGL before every start (`NMachineSpecificOptions.xml`)
- [ ] Confirm with a fresh `PROTON_LOG=1` run in OpenGL mode (no shared-handle warnings)
- [ ] Optional: retest DirectX 11 under umu / newer Proton

## 2. Boxes showing outside Fusion (over Firefox, desktop)
- [ ] After `fusion360 --kill`: do the boxes disappear? (yes = Fusion's pop-up windows; no = display/driver)
- [ ] Graphics mode OpenGL vs DirectX 11: any difference?
- [ ] Z-window fix: test cryinkfly's `GE-Proton10-Fusion` on a copy of the prefix
      (`PROTON_VERSION=GE-Proton10-Fusion FUSION_PREFIX=<copy> fusion360`)
- [ ] Same test under umu (see 4)

## 3. GNOME-style window frame
- [ ] Find out whether Fusion draws its own title bar or Wine/Mutter draws it
- [ ] Test winecfg "Decorate the windows" on/off with "Control the windows" on
- [ ] Check dock grouping: `StartupWMClass` matches Fusion's `wmclass` (Alt+F2 → `lg` → Windows)

## 4. Remove Steam: run with umu
- [ ] Build umu (`./configure.sh --user-install && make install`)
- [ ] `umu-run winecfg` on an empty prefix works
- [ ] Fusion from a copy of the prefix with umu: compare freezes, flashes, boxes with the Steam/Proton version
- [ ] Fresh install without Steam: run the Client Downloader with `umu-run` into a new prefix
- [ ] Sign-in works under umu
- [ ] Switch `bin/fusion360` and `fusion360-check` to umu; drop Steam from the docs and prerequisites

## 5. Flatpak (after 4 works)
- [ ] Manifest: umu + launcher + `.desktop` files (menu entry + `adskidmgr://` handler)
- [ ] First run downloads and installs Fusion into `~/.var/app/<id>/`
- [ ] Sign-in hand-off from the browser into the sandbox
- [ ] NVIDIA GL extension + PRIME variables in the manifest
- [ ] Publish as a `.flatpak` bundle on GitHub releases
