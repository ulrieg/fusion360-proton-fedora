# TODO

## 1. White flashes in the 3D view — done
- [x] Cause: DirectX 11 shared textures fail under Proton → launcher forces OpenGL
- [x] `fusion360-check` reports the graphics driver
- [ ] Test: launcher adds the OpenGL line on a fresh install (no Preferences click)

## 2. Boxes outside Fusion — solved by native Wayland - Sign in handling
- [x] XWayland issue (same with GE-Proton 10 and 11) → native Wayland is the default now
- [x] Clean install on GE-Proton11-16; sign-in works in XWayland mode
- [x] Running in native Wayland after sign-in (`fusion360-check` shows the running mode)
- [x] Launcher: first start automatically in XWayland; sign-in links follow the running mode
- [x] First start switched to native Wayland on the Intel GPU; no XWayland in the default flow
- [x] Wayland sign-in under umu: still crashes GNOME Shell → keep the XWayland first start
- [x] Cause: NVIDIA → Intel frame hand-off (`execbuf ENOMEM` → SIGABRT in `_iris_batch_flush`);
      also once in daily use with DirectX 11. On the Intel iGPU (`FUSION_GPU=intel`): no crash
- [x] Reported with backtraces + Intel test on [Mesa #16162](https://gitlab.freedesktop.org/mesa/mesa/-/work_items/16162) (Mesa 26.2.7 and 26.2.8 crash)
- [ ] Watch #16162 for a patch (recover instead of abort) and test it
- [ ] Rate Fusion's speed on the Intel iGPU (fallback or only a test mode?)
- [ ] Retest after NVIDIA driver / Mesa / GE-Proton updates (26.3.1 still crashes per #16162)
- [ ] Intel sign-in shows a "Sign in Failure" box, but sign-in succeeds after OK (cosmetic; cause unknown)

## 3. Native Wayland: black 3D view
- [x] Cause: Wine stacks Fusion's full-window UI surface above the 3D view (`place_below`, last placed
      on top) → mutter culls it, `Present timed out!` (WAYLAND_DEBUG log, 2026-12-04)
- [x] Wine patch: stack client surfaces in the Win32 Z order (`patches/ge-proton/`), independent review
- [x] v1 built and tested: no black view, but froze after a long session → replaced by v2 (fewer restacks)
- [x] v2 built and tested (2026-12-05): no black view on move/resize/dialogs/new design/design
      switch, 1 `Present timed out` in the whole session
- [x] Launcher + `fusion360-check` prefer the fix build when installed
- [ ] One black 3D view seen once, not reproduced (maybe after moving the window to the other
      screen): note the time (`date`) and keep the log if it happens again
- [x] Reported to GE-Proton with the v2 patch: accepted for the next GE-Proton release
- [x] Freeze: Fusion's notification popup closed by GNOME and reopened by Wine in a loop
      (`Compositor dismissed popup` thousands of times). Also on the release, so not from patch 1.
      Trigger: window restored onto the other screen while the notification shows
- [x] Patch 2 (`patches/ge-proton/winewayland-dont-recreate-popup-dismissed-again.patch`):
      stop recreating a popup dismissed again at the same place; independent review clean
- [x] Build and test patch 2 (2026-12-05): loop stopped — 11 `Compositor dismissed popup`, held back
      5 times (`not recreating it there`) instead of ~560 a second; Fusion kept responding
- [ ] Report patch 2 to GE-Proton as its own issue (draft ready)
- [ ] No 3D view, old picture stays, after closing or switching a changed design (seen in every
      session with the v2 build, never without it; then not reproduced). Log: a Fusion worker thread
      takes the shared OpenGL context once and never gives it back, so new 3D views get no OpenGL.
      If it comes back: gdb backtrace while frozen (troubleshooting), then tell GE
- [ ] Retest with each new GE-Proton release; drop the build once it has the fix
- [ ] Merge the `ge-proton-fix` branch into `main` once it ran a while

## 8. "+" (new design)
- [ ] Whole window black: Fusion's 30 % dimming layer (`SetLayeredWindowAttributes` alpha 76) drawn
      opaque — GNOME lacks `wp_alpha_modifier_v1`. Idea: Wine applies the alpha to the pixels instead
- [ ] "What do you want to create?" has no owner window → opens on the other screen, behind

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
- [ ] `--socket=wayland` (keep `--socket=fallback-x11` only for the manual XWayland fallback)
- [ ] Test the Intel-GPU first start on a fresh prefix
- [ ] NVIDIA GL extension + PRIME variables
- [ ] Publish a `.flatpak` bundle on GitHub releases

## 7. Clipped text
- [x] Fonts (corefonts, Selawik for Segoe UI): no change; Qt GDI engine: no change
- [x] Qt FreeType engine (launcher default): fixes the bold tooltip titles
- [ ] Some O/T still clipped with FreeType; retest with new GE-Proton releases (Wine DirectWrite)
