# Patched GE-Proton (3D view fixes)

In native Wayland mode, GE-Proton11-16 turns Fusion's 3D view black after moving or resizing the
window, opening a dialog or a design, can freeze Fusion when its window moves to the other screen,
and can freeze the 3D view for good after a changed design is closed. `patches/ge-proton/` holds
three Wine patches that fix this. Until GE-Proton ships fixes,
build GE-Proton11-16 with them yourself. The launcher uses that build
(`GE-Proton11-16-fusionfix`) automatically when it's installed, else the official release.

## What was wrong

Fusion draws its UI in a child window covering the whole window (through DXVK, with an opaque
Wayland surface) and the 3D view in an OpenGL child window on top of it. Wine puts the surface of
each child window under the main window's surface with `place_below`, one at a time, so whichever
was placed last ends up on top — not the Windows Z order. Every window change (move, resize, a
dialog taking focus, a new design) restacks the UI surface, which then covers the 3D view. GNOME
skips drawing a fully covered surface: no frame callbacks, `Present timed out!` once a second in the
Wine log, and a black 3D view until Fusion recreates it (tab switch). Fusion also draws its UI on
the thread that waits there, so a covered 3D view can make the whole of Fusion feel frozen.

The patch records the Windows Z order of the windows with such surfaces (one server request when a
window changes order, is shown or hidden) and stacks their surfaces in it, like Windows draws them.
Whenever Wine places one of them on top, the ones that belong above it go straight back on top.
Surfaces are only moved when the order actually changed.

### Freeze when the window changes screen (patch 2)

Fusion keeps a small notification pop-up ("MessageTray") at the bottom-right corner of the screen
it's maximized on. When its window is restored onto the other screen, that pop-up no longer touches
its window, so GNOME closes it — and Wine reopened it at the same place straight away, where GNOME
closed it again, about 130 times a second. Fusion's UI froze meanwhile (log: `Compositor dismissed
popup` thousands of times). This happens on the official GE-Proton11-16 release too.

Patch 2 lets Wine reopen a closed pop-up once, as before. If it's closed again at the same place,
Wine leaves it closed until the pop-up or its window moves, or it's hidden. The notification doesn't
show while it's on the other screen, but Fusion keeps working.

### 3D view frozen until restart after closing a changed design (patch 3)

When a changed design is closed without saving, Fusion frees its GPU data on a short-lived
background thread: the thread borrows Fusion's one shared OpenGL context, deletes the data and ends
without handing the context back. Windows releases it when the thread ends; Wine didn't, so the
context stayed reserved for a thread that no longer existed. Fusion's UI thread could never use it
again: the 3D view froze on the last picture or went black, and every new 3D view stayed empty
until Fusion was restarted. This is a bug in Wine's OpenGL layer (`opengl32`), not the Wayland
driver: it happens on X11 and on upstream Wine too.

Patch 3 releases a context that a thread still holds when the thread ends. Programs that release
their contexts themselves never reach it.

| | |
|---|---|
| Patch 1 (black 3D view) | `patches/ge-proton/winewayland-stack-client-surfaces-v2.patch` |
| Patch 2 (pop-up loop) | `patches/ge-proton/winewayland-dont-recreate-popup-dismissed-again.patch`, applied after patch 1 |
| Patch 3 (frozen 3D view) | `patches/ge-proton/opengl32-release-context-of-exiting-thread.patch` |
| Applies to | GE-Proton11-16 (patches 1–2: Wine Wayland driver `wayland_surface.c`, `window.c`, `waylanddrv.h`; patch 3: `opengl32/wgl.c`) |
| Tested | Patch 1 (2026-12-05): every new 3D view stacked on top, no black view on move, resize, dialogs, new designs, design switching; 1 `Present timed out` in the whole session (moving between screens). One black view seen once, not reproduced |
| Tested | Patch 2 (2026-12-05): loop stopped in Fusion (11 dismissals, 5 held back, instead of thousands); test program: 14,198 dismissals in 10 s on the release, 2 with the patch |
| Tested | Patch 3 (2026-12-05): bug situation came up 5 times in Fusion, recovered every time; test program: release FAIL, patched OK |
| Reported | GE-Proton issues #1091 (patch 1, accepted for the next release), #1092 (patch 2), patch 3 posted |
| Not fixed by it | "+" (new design): whole window black, dialog on the other screen — see Troubleshooting |

## Build

About 1–2 h (CPU only, the GPU doesn't help), 1–2 GB download plus a few GB of build image, ~60 GB
free disk while building. Everything happens in `~/fusion-tests/`, outside this repo.

Run the commands one at a time. Where a line says what it must print, check it before going on.

### 1. Tools

```bash
sudo dnf install -y git make podman autoconf automake perl python3 wget patch xz tar
```

### 2. GE-Proton11-16 source

```bash
mkdir -p ~/fusion-tests/ge-build
```
```bash
cd ~/fusion-tests/ge-build
```
```bash
git clone --depth 1 --shallow-submodules --recurse-submodules --branch GE-Proton11-16 \
    https://github.com/gloriouseggroll/proton-ge-custom
```
```bash
cd ~/fusion-tests/ge-build/proton-ge-custom
```
```bash
git submodule status | grep -E '^[-+U]'
```
Must print nothing (all 45 parts are there).

### 3. Add the patches

Set `REPO` to where this repo is cloned:
```bash
REPO=~/path/to/fusion360-repo
```
```bash
ls -l "$REPO"/patches/ge-proton/*.patch
```
Must list all three patches. If not, fix `REPO` first.
```bash
cp "$REPO"/patches/ge-proton/*.patch patches/wine-hotfixes/pending/
```
```bash
ls -l patches/wine-hotfixes/pending/winewayland-stack-client-surfaces-v2.patch patches/wine-hotfixes/pending/winewayland-dont-recreate-popup-dismissed-again.patch patches/wine-hotfixes/pending/opengl32-release-context-of-exiting-thread.patch
```
Must list all three files.

Add them to GE's patch script, so they're applied last, in order:
```bash
sed -i '/echo "WINE: RUN AUTOCONF TOOLS\/MAKE_REQUESTS"/i\    echo "WINE: -WINEWAYLAND- stack client surfaces in the Win32 Z order v2 (Autodesk Fusion black 3D view)"\n    apply_patch "../patches/wine-hotfixes/pending/winewayland-stack-client-surfaces-v2.patch"\n    echo "WINE: -WINEWAYLAND- dont recreate a popup dismissed again (Autodesk Fusion popup loop)"\n    apply_patch "../patches/wine-hotfixes/pending/winewayland-dont-recreate-popup-dismissed-again.patch"\n    echo "WINE: -OPENGL32- release the context of an exiting thread (Autodesk Fusion frozen 3D view)"\n    apply_patch "../patches/wine-hotfixes/pending/opengl32-release-context-of-exiting-thread.patch"\n' patches/protonprep-valve-staging.sh
```
```bash
grep -n -A1 'Win32 Z order v2\|popup dismissed again\|context of an exiting thread' patches/protonprep-valve-staging.sh
```
Must print the 6 new lines, patch 1 first.

### 4. Apply all patches (once only)

```bash
./patches/protonprep-valve-staging.sh &> patchlog.txt; echo "exit code: $?"
```
```bash
grep -n -A4 'Win32 Z order v2\|popup dismissed again\|context of an exiting thread' patchlog.txt
```
Must show 3x `patching file` under each of the first two, 1x under the third.
```bash
grep -n -E "Hunk #[0-9]+ FAILED|malformed patch|No such file" patchlog.txt
```
Must print nothing.
```bash
grep -c 'toplevel=%p %u/%u hwnd=%p' wine/dlls/winewayland.drv/window.c
```
```bash
grep -c 'not recreating it there' wine/dlls/winewayland.drv/wayland_surface.c
```
```bash
grep -c 'Release a context the exiting thread left current' wine/dlls/opengl32/wgl.c
```
All three must print `1`. If one prints `0`, that patch is not in: **stop, don't build** (see the notes
below).

### 5. Build

```bash
mkdir -p ~/fusion-tests/ge-build/build
```
```bash
cd ~/fusion-tests/ge-build/build
```
```bash
../proton-ge-custom/configure.sh --container-engine=podman --relabel-volumes \
    --build-name=GE-Proton11-16-fusionfix
```
Keeps the laptop awake while it runs:
```bash
systemd-inhibit --what=sleep:idle --why="GE-Proton build" make -j$(nproc) redist &> log; echo "exit code: $?"
```
Must print `exit code: 0`. Follow it from another terminal with `tail -f ~/fusion-tests/ge-build/build/log`.
The finished build is in `~/fusion-tests/ge-build/build/dist/`; it's installed from there below.

### Notes

- **Step 4:** one `can't find file to patch` is expected. GE's own RSX3D patch also edits Wine's
  generated `configure`, which the last preparation step regenerates anyway.
- **GE's script does not stop when a patch file is missing.** It prints `No such file or
  directory` and builds plain GE-Proton under the fix name. The last check of step 4 catches that.
- **A patch missing after step 4?** No new clone needed. The patches only change driver source
  files, so apply the missing one to the prepared source (in order 1, 2, 3), then rebuild Wine (see
  *Rebuild after changing a patch* below):
  ```bash
  cd ~/fusion-tests/ge-build/proton-ge-custom/wine
  ```
  ```bash
  git apply --check "$REPO/patches/ge-proton/winewayland-stack-client-surfaces-v2.patch"
  ```
  Must print nothing; then apply it:
  ```bash
  git apply "$REPO/patches/ge-proton/winewayland-stack-client-surfaces-v2.patch"
  ```
  The same for patch 2:
  ```bash
  git apply --check "$REPO/patches/ge-proton/winewayland-dont-recreate-popup-dismissed-again.patch"
  ```
  ```bash
  git apply "$REPO/patches/ge-proton/winewayland-dont-recreate-popup-dismissed-again.patch"
  ```
  The same for patch 3:
  ```bash
  git apply --check "$REPO/patches/ge-proton/opengl32-release-context-of-exiting-thread.patch"
  ```
  ```bash
  git apply "$REPO/patches/ge-proton/opengl32-release-context-of-exiting-thread.patch"
  ```
  Then the three checks from the end of step 4 (without `wine/` in the path) must all print `1`.
- **Rebuilds:** don't use the `GE-Proton11-16-fusionfix.tar.gz` from a second `make redist`. GE's
  packing step moves the new build *into* the folder left by the first one
  (`GE-Proton11-16-fusionfix/redist/`), so the tar.gz still holds the old build at the top. Install
  from `dist/` as below: it always has the latest build.
- **Rebuild after changing a patch** (e.g. `git apply` or `git apply -R` in `wine/`): don't use
  `make redist` again, rebuild only Wine. `make` skips it while its marker files exist, so delete
  them first:
  ```bash
  cd ~/fusion-tests/ge-build/build && rm -f .wine-x86_64-build .wine-x86_64-dist .wine-i386-build .wine-i386-dist && systemd-inhibit --what=sleep:idle --why="GE-Proton build" make -j$(nproc) wine-dist &> log-wine; echo "exit code: $?"
  ```
  Must print `exit code: 0`; then install from `dist/` as below. (`make wine` does nothing: a
  folder named `wine` makes it count as up to date.)
- **`Error 127` in `src-xz` (`aclocal.m4`):** `make` wants to regenerate xz's build files with a
  tool that isn't there. The files are fine; mark them up to date (in the build copy and the
  source, or it comes back on the next build), then run the build again:
  ```bash
  cd ~/fusion-tests/ge-build && for d in proton-ge-custom/xz build/src-xz; do (cd $d && touch aclocal.m4 && sleep 1 && find . -name Makefile.in -exec touch {} + && touch -c configure config.h.in && echo "fixed $d"); done
  ```
- **Check the time of the build** before installing: if `make` failed, `dist/` still holds the old
  build. `ls -l --time-style=+%H:%M dist/files/lib/wine/x86_64-unix/winewayland.so` (patches 1–2)
  or `dist/files/lib/wine/x86_64-windows/opengl32.dll` (patch 3) must show now.
- **Don't run step 4 twice** on the same clone. To start over, delete
  `~/fusion-tests/ge-build/proton-ge-custom` and begin at step 2.
- `--relabel-volumes` is needed with SELinux.

## Install and check

```bash
fusion360 --kill
```
Remove an older fix build, if any:
```bash
rm -rf ~/.local/share/Steam/compatibilitytools.d/GE-Proton11-16-fusionfix
```
Install straight from the build's `dist/` folder (the same files the tar.gz would hold):
```bash
cp -a ~/fusion-tests/ge-build/build/dist ~/.local/share/Steam/compatibilitytools.d/GE-Proton11-16-fusionfix
```
```bash
grep -c -a 'toplevel=%p %u/%u hwnd=%p' ~/.local/share/Steam/compatibilitytools.d/GE-Proton11-16-fusionfix/files/lib/wine/x86_64-unix/winewayland.so
```
```bash
grep -c -a 'not recreating it there' ~/.local/share/Steam/compatibilitytools.d/GE-Proton11-16-fusionfix/files/lib/wine/x86_64-unix/winewayland.so
```
Both must print `1`. If one prints `0`, the installed build lacks that patch: **don't test**, go
back to the notes above. Patch 3 has no text to search for in the built file; the check at the end
of step 4 covers it, and the test program in `patches/ge-proton/tests/` shows it in a few seconds
(see the next section).
```bash
fusion360-check
```
Must say `GE-Proton11-16-fusionfix present (used by fusion360)`.

Back to the release for a run: first `fusion360 --kill`, then
`PROTON_VERSION=GE-Proton11-16-x86_64 fusion360`. Always run `fusion360 --kill` before switching
builds.

## Test on a prefix copy

The first start with a new build updates the prefix, so test on a copy.

First stop everything from earlier runs. Fusion runs only once: a leftover Fusion or wineserver
from another build would take over the new start, with the old driver still loaded.
```bash
fusion360 --kill
```
```bash
for b in GE-Proton11-16-fusionfix GE-Proton11-16-x86_64; do
  for p in ~/fusion-tests/prefix-fix/pfx ~/.local/share/fusion360/pfx; do
    WINEPREFIX=$p ~/.local/share/Steam/compatibilitytools.d/$b/files/bin/wineserver -k 2>/dev/null
  done
done
```
```bash
pgrep -af 'wineserver|wine64|wine-preloader|Fusion360|explorer.exe|pressure-vessel|umu'
```
Must print nothing. If something is listed, `kill` it by its number and check again.

```bash
rm -rf ~/fusion-tests/prefix-fix
```
```bash
cp -a ~/.local/share/fusion360 ~/fusion-tests/prefix-fix
```
```bash
mkdir -p ~/fusion-tests/logs
```
```bash
rm -f ~/fusion-tests/logs/steam-default.log*
```
```bash
PROTON_LOG=1 PROTON_LOG_DIR=$HOME/fusion-tests/logs WINEDEBUG=+timestamp,+pid,+tid,+waylanddrv FUSION_PREFIX=$HOME/fusion-tests/prefix-fix fusion360
```

Test, in this order:
1. Open a design. Drag the title bar, resize, maximise and un-maximise, open a dialog.
2. Create a new design, then switch fast between 3–4 designs for a few minutes.
3. Start a new design, minimise Fusion while it loads, then restore it.
4. Pop-up loop (patch 2): maximise Fusion on one screen, save a design so a notification shows at
   the bottom right, then un-maximise Fusion while it's showing so it jumps to the other screen.
   Fusion must keep responding.
5. Frozen 3D view (patch 3), a few times: "+", create a design, draw something (the tab gets a
   `*`), close it with **Don't save**, open another design. Its 3D view must appear.
6. Keep working normally for a longer session.

Patch 3 without Fusion: the test program makes a worker thread take an OpenGL context and exit
without releasing it, then tries to use the context again (`RESULT: OK` with patch 3, `FAIL`
without). Build it once (`sudo dnf install mingw64-gcc`), then run it:
```bash
mkdir -p ~/fusion-tests/gl-test && cd ~/fusion-tests/gl-test && x86_64-w64-mingw32-gcc "$REPO"/patches/ge-proton/tests/gl-thread-exit-test.c -o gl-thread-exit-test.exe -lopengl32 -lgdi32
```
```bash
cd ~/fusion-tests/gl-test && rm -f gl-thread-exit-test.txt; WINEPREFIX=$PWD/pfx GAMEID=0 PROTONPATH=$HOME/.local/share/Steam/compatibilitytools.d/GE-Proton11-16-fusionfix umu-run ./gl-thread-exit-test.exe >/dev/null 2>&1; cat gl-thread-exit-test.txt
```
Must end in `RESULT: OK`.

If the 3D view goes black or freezes, save the log straight away (from another terminal):
```bash
cp ~/fusion-tests/logs/steam-default.log ~/fusion-tests/black-$(date +%H%M).log
```

Then check:
```bash
fusion360 --kill
```
```bash
grep -c 'update_client_stack_order' ~/fusion-tests/logs/steam-default.log
```
Must be more than `0`, otherwise this run didn't use the patch.
```bash
grep -c 'Present timed out' ~/fusion-tests/logs/steam-default.log
```
`0`, or a few at start.
```bash
grep -c 'Compositor dismissed popup' ~/fusion-tests/logs/steam-default.log
```
A handful at most (before patch 2: hundreds to thousands in a loop).
```bash
grep -c 'not recreating it there' ~/fusion-tests/logs/steam-default.log
```
At least `1` if step 4 triggered the loop: patch 2 stopped it.

For patch 3, add `+wgl,+thread` to `WINEDEBUG` and run `bash "$REPO"/patches/ge-proton/tests/fusion-check`
after test 5: its last line must say *Fusion recovered every time (fix working)*. If it says the bug
situation didn't come up, repeat test 5.
```bash
grep 'update_client_stack_order' ~/fusion-tests/logs/steam-default.log | tail -20
```
Lists the windows bottom to top (`toplevel=… 2/3 hwnd=…`): the 3D view's window must come after
(above) the UI window, the full-size one. A big design can show black for a while after switching
tabs: Fusion rebuilds its 3D view then (no `Present timed out`).

To send the log:
```bash
cd ~/fusion-tests/logs
```
```bash
xz -k -f -9 steam-default.log
```
```bash
zip -j ~/fusion-tests/fusion-v2-test-logs.zip steam-default.log.xz
```

## Clean up

Keep `GE-Proton11-16-fusionfix` (~1 GB) in `compatibilitytools.d` — it's what Fusion runs on.
Keep `~/fusion-tests/ge-build` only while you may rebuild.

```bash
fusion360 --kill
```
```bash
rm -rf ~/fusion-tests/ge-build ~/fusion-tests/prefix-fix ~/fusion-tests/logs ~/fusion-tests/gl-test
```
```bash
podman rmi registry.gitlab.steamos.cloud/proton/steamrt4/sdk/x86_64:4.0.20260714.251823-0
```
Only unused images; leaves your other containers alone:
```bash
podman image prune
```

Don't use `podman system prune`: it also removes stopped containers, such as Paperless when it isn't
running. `~/.ccache` (about 2 GB) speeds up a rebuild; delete it with `rm -rf ~/.ccache` when done.

When GE-Proton releases a version with all three fixes, delete the build
(`rm -rf ~/.local/share/Steam/compatibilitytools.d/GE-Proton11-16-fusionfix`) and move
`PROTON_RELEASE` in `bin/fusion360` and `bin/fusion360-check` to that version.
