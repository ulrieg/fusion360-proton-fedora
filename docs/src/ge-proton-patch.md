# Patched GE-Proton (black 3D view fix)

In native Wayland mode, GE-Proton11-16 turns Fusion's 3D view black after moving or resizing the
window, opening a dialog or a design. `patches/ge-proton/` holds a Wine patch that fixes it. Until
GE-Proton ships a fix, build GE-Proton11-16 with it yourself. The launcher uses that build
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

| | |
|---|---|
| Patch | `patches/ge-proton/winewayland-stack-client-surfaces-v2.patch` |
| Applies to | GE-Proton11-16 (Wine Wayland driver: `wayland_surface.c`, `window.c`, `waylanddrv.h`) |
| Tested | v2 (2026-12-05): every new 3D view stacked on top, no black view on move, resize, dialogs, new designs, design switching; 1 `Present timed out` in the whole session (moving between screens). One black view seen once, not reproduced |
| Known freeze | Not from this patch: Fusion's 1×1 helper pop-up gets closed by GNOME and reopened by Wine in a loop (`Compositor dismissed popup` thousands of times), which blocks Fusion's UI — black/frozen until `fusion360 --kill` |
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

### 3. Add the patch

Set `REPO` to where this repo is cloned:
```bash
REPO=~/path/to/fusion360-repo
```
```bash
ls -l "$REPO/patches/ge-proton/winewayland-stack-client-surfaces-v2.patch"
```
Must list the file. If not, fix `REPO` first.
```bash
cp "$REPO/patches/ge-proton/winewayland-stack-client-surfaces-v2.patch" patches/wine-hotfixes/pending/
```
```bash
ls -l patches/wine-hotfixes/pending/winewayland-stack-client-surfaces-v2.patch
```
Must list the file.

Add it to GE's patch script, so it's applied last:
```bash
sed -i '/echo "WINE: RUN AUTOCONF TOOLS\/MAKE_REQUESTS"/i\    echo "WINE: -WINEWAYLAND- stack client surfaces in the Win32 Z order v2 (Autodesk Fusion black 3D view)"\n    apply_patch "../patches/wine-hotfixes/pending/winewayland-stack-client-surfaces-v2.patch"\n' patches/protonprep-valve-staging.sh
```
```bash
grep -n -A1 'Win32 Z order v2' patches/protonprep-valve-staging.sh
```
Must print the 2 new lines.

### 4. Apply all patches (once only)

```bash
./patches/protonprep-valve-staging.sh &> patchlog.txt; echo "exit code: $?"
```
```bash
grep -n -A4 'Win32 Z order v2' patchlog.txt
```
Must show 3x `patching file`.
```bash
grep -n -E "Hunk #[0-9]+ FAILED|malformed patch|No such file" patchlog.txt
```
Must print nothing.
```bash
grep -c 'toplevel=%p %u/%u hwnd=%p' wine/dlls/winewayland.drv/window.c
```
Must print `1`. If it prints `0`, the patch is not in: **stop, don't build** (see the notes below).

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
- **GE's script does not stop when the patch file is missing.** It prints `No such file or
  directory` and builds plain GE-Proton under the fix name. The last check of step 4 catches that.
- **Patch missing after step 4?** No new clone needed. The patch only changes driver source files,
  so apply it to the prepared source, then run step 5 again (only the driver recompiles):
  ```bash
  cd ~/fusion-tests/ge-build/proton-ge-custom/wine
  ```
  ```bash
  git apply --check "$REPO/patches/ge-proton/winewayland-stack-client-surfaces-v2.patch"
  ```
  Must print nothing.
  ```bash
  git apply "$REPO/patches/ge-proton/winewayland-stack-client-surfaces-v2.patch"
  ```
  ```bash
  grep -c 'toplevel=%p %u/%u hwnd=%p' dlls/winewayland.drv/window.c
  ```
  Must print `1`.
- **Rebuilds:** don't use the `GE-Proton11-16-fusionfix.tar.gz` from a second `make redist`. GE's
  packing step moves the new build *into* the folder left by the first one
  (`GE-Proton11-16-fusionfix/redist/`), so the tar.gz still holds the old build at the top. Install
  from `dist/` as below: it always has the latest build.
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
Must print `1`. If it prints `0`, the installed build has no patch: **don't test**, go back to the
notes above.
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
4. Keep working normally for a longer session (v1 froze after a while).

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
rm -rf ~/fusion-tests/ge-build ~/fusion-tests/prefix-fix ~/fusion-tests/logs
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

When GE-Proton releases a version with the fix, delete the build
(`rm -rf ~/.local/share/Steam/compatibilitytools.d/GE-Proton11-16-fusionfix`) and move
`PROTON_RELEASE` in `bin/fusion360` and `bin/fusion360-check` to that version.
