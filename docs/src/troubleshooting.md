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
| "Proton not found" | reinstall GE-Proton11-16-x86_64 (or the [patched build](ge-proton-patch.md)) or set `PROTON_VERSION` |
| "umu-run not found" | build umu-launcher (see [Setup](setup.md)); `~/.local/bin` must be on `PATH` |
| `MESA-EGL: … failed to create dri2 screen` | harmless: Mesa is asked about the NVIDIA card, NVIDIA's EGL takes over |
| Odd crashes when started from a VS Code / venv terminal | venv CUDA libs in `LD_LIBRARY_PATH`; the launcher clears it — or start from the menu |
| Long silence on first `fusion360` | normal (Proton updating the prefix) — don't Ctrl+C |
| White flashes in the 3D view | DirectX 11 in use — the launcher forces OpenGL; check you didn't start with `FUSION_OPENGL=0` |
| Boxes over other apps / Firefox | XWayland mode only — use the default (native Wayland) |
| Wayland mode: 3D view black after move, resize, a dialog or opening a design; Wine log: `Present timed out!` every second | Wine stacks Fusion's UI surface above the 3D view. Fix: [patched GE-Proton](ge-proton-patch.md). With the release: switch tab and back |
| "+" (new design): whole window black, "What do you want to create?" not visible | Fusion's dimming layer is drawn opaque (GNOME lacks `wp_alpha_modifier_v1`); the dialog opens on the other screen, behind. Activities overview → pick the dialog |
| Big design black for a few seconds after switching or closing a tab (no `Present timed out`) | Fusion rebuilding its 3D view: wait |
| Wayland mode: Fusion freezes, window black or unchanged; Wine log: `Compositor dismissed popup` thousands of times | Fusion's notification pop-up is closed by GNOME and reopened by Wine in a loop, blocking Fusion. Happens when the window is restored onto the other screen while a notification shows, also on the release. `fusion360 --kill`; avoid it by keeping Fusion maximised. Fixed by patch 2 in [Patched GE-Proton](ge-proton-patch.md) |
| 3D view stays on the old picture or black after closing a changed design with Don't save; new 3D views stay empty until restart | Fusion's cleanup thread ends while holding the shared OpenGL context, and Wine kept it reserved for the dead thread (a Wine `opengl32` bug, also on X11 and the release). `fusion360 --kill` and start again. Fixed by patch 3 in [Patched GE-Proton](ge-proton-patch.md) |
| Can't drag Fusion to the other screen (XWayland) | Super+Shift+←/→, or use the default Wayland mode |
| Whole desktop logs out; journal: `intel: the execbuf ioctl keeps returning ENOMEM`, then GNOME Shell `SIGABRT` in `_iris_batch_flush` | NVIDIA → Intel frame hand-off in Wayland mode (sign-in window, DirectX 11). The launcher does the first start on the Intel GPU; re-sign-in: `FUSION_GPU=intel fusion360`; if it happens in daily use: `FUSION_GPU=intel` (no crash, slower 3D) or `FUSION_WAYLAND=0`. Tracked: [Mesa #16162](https://gitlab.freedesktop.org/mesa/mesa/-/work_items/16162) (iris aborts after 16 s of ENOMEM), [GE-Proton #975](https://github.com/GloriousEggroll/proton-ge-custom/issues/975) |
| Fusion still on XWayland although started with `fusion360` | an earlier `FUSION_WAYLAND=0` session is still running: `fusion360 --kill`, start again. `fusion360-check` shows the running mode |
| Windows-style title bar + thin white border (Wayland mode) | drawn by Wine on GNOME; no fix yet (Wine bugs 56726, 58271) — see [How it works](how-it-works.md#wayland) |
| GNOME "not responding" while Fusion loads | `gsettings set org.gnome.mutter check-alive-timeout 20000` |
| GE-Proton 11 download is 9 bytes | file names have `-x86_64`; see [Setup](setup.md) |
| Black 3D view, not one of the above | switch OpenGL ↔ DirectX 11 |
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

**2026-12-05 — Frozen 3D view: patch 3.** Cause of the stuck OpenGL context found with
`+wgl,+opengl,+thread`: after a changed design is closed with Don't save, a short-lived Fusion
thread makes the shared context current, deletes the design's buffers (11 `glDeleteBuffers`) and
exits without releasing it. Wine's `opengl32` frees nothing on thread exit, so the context stays
bound to the dead thread: the UI thread's `wglMakeCurrent` fails with `ERROR_BUSY` (2,108 times,
0 reached the driver), its GL calls go to `null_gl*`, and new 3D views never get OpenGL. Not from
v2 (v2 only changed the timing). Patch 3 releases the context on thread exit: in Fusion the
situation came up 5 times in two sessions and Fusion recovered every time. A test program
(`patches/ge-proton/tests/gl-thread-exit-test.c`) shows it in a second: release FAIL, patched OK;
upstream Wine 9.0 fails the same way. Reported to GE-Proton. Also: a test program for patch 2
(`popup-loop-test.c`: 14,198 dismissals in 10 s on the release, 2 with the patch) and
`fusion-check`, which reads a log and says whether the bug came up and the fix caught it.

**2026-12-05 — Patch 2 tested; a stuck OpenGL context.** Patch 2 in Fusion: the window restored
onto the other screen while the notification showed; 11 `Compositor dismissed popup`, 5 times held
back, instead of ~2,800 in 5 s before. Fusion kept responding. Separately, with the v2 build a 3D
view sometimes stayed on the old picture after closing or switching a changed design. A/B: every
v2 session had 3D views that never got OpenGL (2–5), two sessions without v2 had none (21 views).
`+wgl` log: a Fusion worker thread takes the shared OpenGL context once (on a small hidden helper
window) and never gives it back; Wine then refuses it to the UI thread (busy on another thread), so
new 3D views get no OpenGL. Why only with v2 is unknown; later runs didn't reproduce it. Rebuild
lessons now in [Patched GE-Proton](ge-proton-patch.md): `make wine-dist`, and the xz `Error 127`.

**2026-12-05 — Pop-up loop: patch 2.** The freeze at the end of the v2 test also happens on the
official GE-Proton11-16 release (281 `Compositor dismissed popup` for one window), so it's not from
the stacking patch. Trigger: Fusion's notification pop-up ("MessageTray") sits at the bottom right of
the screen Fusion is maximised on; when the window is restored onto the other screen, the pop-up no
longer touches it, GNOME closes it, and Wine reopened it at once, ~130 times a second. Patch 2
reopens it once, then leaves it closed until the pop-up or its window moves or it's hidden.
Independent review clean; tested the same day (see below).

**2026-12-05 — Black 3D view fix v2 tested.** v1 had fixed the black view but froze after a long
session, so v2 moves surfaces only when the Win32 order changed or Wine placed one on top, and
commits once. Pitfalls on the way, now in [Patched GE-Proton](ge-proton-patch.md): the patch file
wasn't copied (GE's script went on without it), and a second `make redist` packs the old build
(install from `dist/`). Test (~7 min, log with `update_client_stack_order` lines): each new 3D view
stacked on top, no black view on move, resize, dialogs, new designs, design switching; 1 `Present
timed out` (window moving between screens). One black view seen once, not reproduced. The freeze at
the end was something else: Fusion's 1×1 helper popup dismissed by mutter and recreated by Wine
~27,000 times in 30 s (`xdg_popup_handle_done`), blocking the UI thread — maybe also v1's freeze.

**2026-12-04 — Black 3D view in Wayland mode: cause found, fixed.** Triggers: moving or resizing
the window, a dialog taking focus, opening a design; same on the Intel GPU, with DXVK and WineD3D;
not under XWayland. Fusion kept rendering and taking input (orbit applied while black); only a
tab switch helped. `+waylanddrv` log: every swap of the 3D view `Present timed out!`, no frame
callbacks. `WAYLAND_DEBUG=client`: the full-window UI child (DXVK, opaque region) and the
OpenGL 3D child are both sub-surfaces placed with `place_below(parent)`; after a configure the UI
one is placed last → on top → mutter culls the 3D view. A tab switch recreates the 3D child,
which is then placed last. Wrote a Wine patch that stacks client surfaces in the Win32 Z order
(`patches/ge-proton/`), reviewed independently, built GE-Proton11-16 with it (37 min): no black
view on move, resize, dialogs, design switching; 0 `Present timed out`. Launcher prefers the
build. Still open: "+" (new design) draws the window black (dimming layer opaque without
`wp_alpha_modifier_v1`) and opens its dialog on the other screen.

**2026-12-03 — Cause of the GNOME Shell crashes.** 5 crashes today (4 at sign-in in Wayland
mode, 1 in daily use with DirectX 11). Each: `intel: the execbuf ioctl keeps returning ENOMEM`,
~15 s later SIGABRT in `_iris_batch_flush` ← `iris_fence_flush` ← `eglSwapBuffers` (mutter
presenting its frame). (ABRT's `iris_nir_analyze_ubo_ranges` label was wrong: no debug symbols.)
Same as Mesa #16162 (iris retries ENOMEM for 16 s, then aborts; niri + NVIDIA client there too) and GE-Proton #975. Still crashes on Mesa 26.2.8; 26.3.1 crashes too (niri report). Reported with backtraces on #16162. Fusion on the Intel
iGPU in Wayland mode (`FUSION_GPU=intel`, needed an EGL vendor override): sign-out/sign-in
works, no ENOMEM, sign-in window renders (black on NVIDIA) → the NVIDIA → Intel hand-off.
Sign-in links now also follow the running Fusion's GPU. First start switched from XWayland to
native Wayland on Intel — XWayland is no longer used automatically.

**2026-12-03 — Install without Steam.** Removed everything, installed with `umu-run` into
`~/.local/share/fusion360`. Found: umu prefixes have `pfx -> .`, and `find "$PREFIX/pfx"` doesn't
follow it (`AdskIdentityManager.exe missing`) → search from `pfx/drive_c`. Sign-in link hung:
umu's `waitforexitandrun` waits for the running Fusion → `PROTON_VERB=runinprefix` for links.
Menu icon did nothing: GNOME's `PATH` lacks `~/.local/bin` → launcher adds it, logs to `launch.log`.
Wayland sign-in retested: GNOME Shell crashed again (cause: entry above).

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
(Wine bugs 56726, 58271). Resize/"+" black view: no existing report found — not reported yet (see 2026-12-04).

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

Versions: Fedora 44 GNOME 50 Wayland · NVIDIA 620.73.04, RTX 4060 Laptop · GE-Proton11-16 + Z-order patch (earlier: 10-32)
