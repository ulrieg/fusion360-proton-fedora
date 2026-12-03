# Troubleshooting & maintenance

## First steps

1. `fusion360-check` — the `[FAIL]` lines name the broken layer.
2. Run `fusion360` in a terminal and read the errors.
3. Started from the menu or a sign-in link: read `~/.cache/fusion360-proton/launch.log`
   (last 3 starts: `.1`, `.2`). It holds one-time sign-in codes — don't publish it.
4. Proton log (goes to the terminal, so save it with `tee`):
   ```bash
   PROTON_LOG=1 fusion360 2>&1 | tee ~/fusion-run.log
   grep -c 'shared handle' ~/fusion-run.log     # DXVK shared-texture failures
   ```

## Known problems

| Symptom | Fix |
|---|---|
| "Your system settings, firewall… preventing sign in" | You signed in from the install session. Close it, use `fusion360` |
| Browser hands the sign-in link over, nothing happens | `launch.log`; two `proton waitforexitandrun … AdskIdentityManager` in `pgrep -af proton` = old launcher without `PROTON_VERB=runinprefix` |
| Menu icon does nothing, terminal works | GNOME's `PATH` lacks `~/.local/bin` (umu-run); the launcher adds it — see `launch.log` |
| Sign-in doesn't return | `./install.sh`; check `xdg-open` is `/usr/bin/xdg-open`; or `fusion360 'adskidmgr://…'` |
| "Executable not found" | Fusion update moved files — check the `find` path in `bin/fusion360` |
| "Proton not found" | reinstall GE-Proton11-16-x86_64 or change `PROTON_VERSION` |
| "umu-run not found" | build umu-launcher (see [Setup](setup.md)); `~/.local/bin` must be on `PATH` |
| `MESA-EGL: … failed to create dri2 screen` | harmless: Mesa tries the NVIDIA card first, NVIDIA's driver takes over |
| Odd crashes when started from a VS Code / venv terminal | venv CUDA libs in `LD_LIBRARY_PATH`; the launcher clears it — or start from the menu |
| Long silence on first `fusion360` | normal (Proton updating the prefix) — don't Ctrl+C |
| White flashes in the 3D view | DirectX 11 in use — the launcher forces OpenGL; check you didn't start with `FUSION_OPENGL=0` |
| Boxes over other apps / Firefox | XWayland mode only — use the default (native Wayland) |
| Wayland mode: 3D view black after resize or "+" | Wine-Wayland driver; wait, or switch tab and back. Keep Fusion maximised |
| Can't drag Fusion to the other screen (XWayland) | Super+Shift+←/→, or use the default Wayland mode |
| Whole desktop freezes / logs out (GNOME Shell `SIGABRT` in `iris_nir_analyze_ubo_ranges`) | Mesa Intel driver bug, triggered by the sign-in in Wayland mode. The launcher does the first start in XWayland; for a later re-sign-in use `FUSION_WAYLAND=0 fusion360` |
| Fusion still on XWayland although started with `fusion360` | an earlier `FUSION_WAYLAND=0` session is still running: `fusion360 --kill`, start again. `fusion360-check` shows the running mode |
| Windows-style title bar + thin white border (Wayland mode) | drawn by Wine on GNOME; no fix yet (Wine bugs 56726, 58271) — see [How it works](how-it-works.md#wayland) |
| GNOME "not responding" while Fusion loads | `gsettings set org.gnome.mutter check-alive-timeout 20000` |
| GE-Proton 11 download is 9 bytes | file names have `-x86_64`; see [Setup](setup.md) |
| Black 3D view | switch OpenGL ↔ DirectX 11 |
| Clipped text (first letter of tooltip titles) | the launcher uses Qt's FreeType engine; compare with `FUSION_QT_FONTENGINE=native fusion360` |
| Slow, not in `nvidia-smi` | running on Intel — check the NVIDIA block in `bin/fusion360` |
| Middle-drag does nothing | `sudo libinput debug-events`: no `BTN_MIDDLE` = the mouse doesn't send it |
| Generic icon | install Fusion first, then `./install.sh` again |
| Pasted command with `# comment` fails (zsh) | add `setopt interactivecomments` to `~/.zshrc` |

## Testing a fix safely

Experiment on a copy of the prefix, never the real one:

```bash
mkdir -p ~/fusion-tests
cp -a "$(cat ~/.config/fusion360-proton/prefix)" ~/fusion-tests/prefix-copy
PROTON_VERSION=<other-proton> FUSION_PREFIX=~/fusion-tests/prefix-copy fusion360
```

Same routine every time: new design → sketch + extrude → orbit/move for a minute →
switch to Firefox and back. Note freezes, white flashes, boxes.
Don't sign in from the copy — the browser hands the link to the real prefix.
To stop a test session, give `--kill` the same variables:
`PROTON_VERSION=<other-proton> FUSION_PREFIX=~/fusion-tests/prefix-copy fusion360 --kill`

## Maintaining with git

The repo is the source of truth; `./install.sh` regenerates the installed copies.

- **Fix:** `fusion360-check` → edit → `./install.sh` → test → log below → `git commit -am "Fix: …"`
- **Experiment:** on a branch (`git switch -c experiments`); back with `git switch main && ./install.sh`
- **Docs:** `sudo dnf install mdbook`, `mdbook serve docs --open`

## Fix log

Newest first.

**2026-12-03 — Install without Steam.** Removed everything, installed with `umu-run` into
`~/.local/share/fusion360`. Found: umu prefixes have `pfx -> .`, and `find "$PREFIX/pfx"` doesn't
follow it (`AdskIdentityManager.exe missing`) → search from `pfx/drive_c`. Sign-in link hung:
umu's `waitforexitandrun` waits for the running Fusion → `PROTON_VERB=runinprefix` for links.
Menu icon did nothing: GNOME's `PATH` lacks `~/.local/bin` → launcher adds it, logs to `launch.log`.
Wayland sign-in retested: GNOME Shell SIGABRT in Mesa `iris_nir_analyze_ubo_ranges` (Mesa 26.2.7;
26.2.8 has no matching fix) → keep the XWayland first start.

**2026-12-03 — Clipped text.** "P" of the *Press Pull* tooltip cut off. corefonts/tahoma/fontsmooth
and Selawik for Segoe UI: no change. Qt's GDI engine: no change. Qt's FreeType engine
(`QT_QPA_PLATFORM=windows:fontengine=freetype`): P fixed, some O/T still clipped. Launcher default.

**2026-12-03 — Automatic first start in XWayland.** Launcher detects a fresh prefix (no
`NMachineSpecificOptions.xml`) and uses XWayland for that start; sign-in links follow the
running Fusion's mode. No manual `FUSION_WAYLAND=0` needed on a fresh install.

**2026-12-03 — umu instead of direct `proton run`.** umu-launcher 1.4.4 + GE-Proton11-16 in
the steamrt4 container: same behaviour as before (resize black view unchanged), ProtonFixes
now run. Found a Python venv's CUDA libs leaking in via `LD_LIBRARY_PATH` → launcher clears it.

**2026-12-03 — Window frame in Wayland mode.** winecfg "decorate" off: no change. Wine draws
its own frame under the Wayland driver; GNOME has no server-side decorations. Upstream limitation
(Wine bugs 56726, 58271). Resize/"+" black view: no existing report found — reported to GE-Proton.

**2026-12-03 — GNOME Shell crashes on first start.** Fresh prefix, first start and sign-in in
native Wayland mode: GNOME Shell aborted 3× (SIGABRT, no stack trace), session logged out.
First start + sign-in in XWayland mode (`FUSION_WAYLAND=0`) worked; Wayland mode fine afterwards.

**2026-12-03 — Clean install on GE-Proton11-16, native Wayland by default.** Dropped
GE-Proton10-32 and the prefix copy; one prefix, `FUSION_WAYLAND=0` as XWayland fallback.

**2026-12-03 — Native Wayland mode.** GE-Proton11-16 + `PROTON_ENABLE_WAYLAND=1` + OpenGL:
no boxes, moves between screens, Home works, starts faster. 3D view goes black for a while on
resize and on "+" (same with DirectX 11; refresh rate 100/60 Hz makes no difference).
GE-Proton11-16 in XWayland mode: same as 10-32 but slower start, still boxes.
10-32 in Wayland mode: black Home tab. → Added `FUSION_WAYLAND=1` mode.

**2026-12-03 — White flashes.** Not the GPU (same on Intel via `FUSION_GPU=intel`), not the
navigation bar. `PROTON_LOG=1` showed DXVK shared-texture failures in DirectX 11 mode
(`Failed to open shared NT handle`, `Failed to create keyed mutex`). Switching to OpenGL stopped them.

**2026-12-03 — Icon.** Fusion360.ico from the Start-menu shortcut; `icotool` chokes on it, so `install.sh` copies the PNG out with Python.

**2026-12-03 — Middle mouse button.** Middle-drag did nothing; `libinput debug-events`
showed no `BTN_MIDDLE` — hardware, new mouse needed.

**2026-12-02 — Working setup.** Signed in and running. Found on the way:
- Fusion installs to `users/steamuser/AppData/Local/...`, not `Program Files` → scripts search `drive_c`.
- Sign-in error box when signing in from the Steam install session → sign in via `fusion360`.
- `PROTON_ENABLE_WAYLAND=1` → black 3D view.

**2026-12-01 — libheif i686 conflict.** `dnf install steam` failed with Updates repo off →
install with `--enable-repo=updates`.

Versions: Fedora 44 GNOME Wayland · NVIDIA 620.73.04, RTX 4060 Laptop · GE-Proton11-16 (earlier: 10-32)
