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
| Tested | v1 (2026-12-04): no black view, 0 `Present timed out`, but the 3D view froze after a long session. v2: reviewed and compile-tested, **not yet run in Fusion** |
| Not fixed by it | "+" (new design): whole window black, dialog on the other screen — see Troubleshooting |

## Build

About 1–2 h (CPU only, the GPU doesn't help), 1–2 GB download plus a few GB of build image, ~60 GB
free disk while building. Everything happens in `~/fusion-tests/`, outside this repo.

```bash
# 1. tools
sudo dnf install -y git make podman autoconf automake perl python3 wget patch xz tar

# 2. GE-Proton11-16 source (shallow), check all parts are there
mkdir -p ~/fusion-tests/ge-build && cd ~/fusion-tests/ge-build
git clone --depth 1 --shallow-submodules --recurse-submodules --branch GE-Proton11-16 \
    https://github.com/gloriouseggroll/proton-ge-custom
cd proton-ge-custom
git submodule status | grep -E '^[-+U]'      # must print nothing (45 parts)

# 3. add the patch, applied last
cp <this repo>/patches/ge-proton/winewayland-stack-client-surfaces-v2.patch \
   patches/wine-hotfixes/pending/
sed -i '/echo "WINE: RUN AUTOCONF TOOLS\/MAKE_REQUESTS"/i\    echo "WINE: -WINEWAYLAND- stack client surfaces in the Win32 Z order v2 (Autodesk Fusion black 3D view)"\n    apply_patch "../patches/wine-hotfixes/pending/winewayland-stack-client-surfaces-v2.patch"\n' \
   patches/protonprep-valve-staging.sh
grep -n -A1 'Win32 Z order v2' patches/protonprep-valve-staging.sh   # the 2 new lines

# 4. apply all patches - once only
./patches/protonprep-valve-staging.sh &> patchlog.txt; echo "exit code: $?"
grep -n -A4 'Win32 Z order v2' patchlog.txt     # 3x "patching file"
grep -n -E "Hunk #[0-9]+ FAILED|malformed patch" patchlog.txt   # nothing

# 5. build (keeps the laptop awake while it runs)
cd ~/fusion-tests/ge-build && mkdir -p build && cd build
../proton-ge-custom/configure.sh --container-engine=podman --relabel-volumes \
    --build-name=GE-Proton11-16-fusionfix
systemd-inhibit --what=sleep:idle --why="GE-Proton build" \
    make -j$(nproc) redist &> log; echo "exit code: $?"
```

Notes:
- **Step 4:** one `can't find file to patch` is expected. GE's own RSX3D patch also edits Wine's
  generated `configure`, which the last preparation step regenerates anyway.
- **Step 4 again?** Only on a fresh clone: the script must not run twice on the same source. To
  change the patch, delete `~/fusion-tests/ge-build/proton-ge-custom` and start again at step 2.
- **Step 5:** `--relabel-volumes` is needed with SELinux. Follow it with
  `tail -f ~/fusion-tests/ge-build/build/log`.

## Install and check

```bash
fusion360 --kill
rm -rf ~/.local/share/Steam/compatibilitytools.d/GE-Proton11-16-fusionfix   # an older fix build
tar -xf ~/fusion-tests/ge-build/build/GE-Proton11-16-fusionfix.tar.gz \
    -C ~/.local/share/Steam/compatibilitytools.d/
grep -c -a 'toplevel=%p %u/%u hwnd=%p' \
    ~/.local/share/Steam/compatibilitytools.d/GE-Proton11-16-fusionfix/files/lib/wine/x86_64-unix/winewayland.so   # 1
fusion360-check        # "GE-Proton11-16-fusionfix present (used by fusion360)"
```

Back to the release for a run: `fusion360 --kill`, then `PROTON_VERSION=GE-Proton11-16-x86_64 fusion360`.
Always run `fusion360 --kill` before switching builds.

## Test on a prefix copy

The first start with a new build updates the prefix, so try it on a copy first:

```bash
rm -rf ~/fusion-tests/prefix-fix
cp -a ~/.local/share/fusion360 ~/fusion-tests/prefix-fix
mkdir -p ~/fusion-tests/logs && rm -f ~/fusion-tests/logs/steam-default.log*
PROTON_LOG=1 PROTON_LOG_DIR=$HOME/fusion-tests/logs WINEDEBUG=+timestamp,+pid,+tid,+waylanddrv \
FUSION_PREFIX=$HOME/fusion-tests/prefix-fix fusion360
```

Test, in this order:
1. Open a design. Drag the title bar, resize, maximise and un-maximise, open a dialog.
2. Create a new design, then switch fast between 3–4 designs for a few minutes.
3. Start a new design, minimise Fusion while it loads, then restore it.
4. Keep working normally for a longer session (v1 froze after a while).

Then:

```bash
fusion360 --kill
grep -c 'Present timed out' ~/fusion-tests/logs/steam-default.log            # 0, or a few at start
grep 'update_client_stack_order' ~/fusion-tests/logs/steam-default.log | tail -20
```

The second command lists the windows bottom to top (`toplevel=… 2/3 hwnd=…`): the 3D view's window
must come after (above) the UI window, the full-size one. A big design can show black for a while
after switching tabs: Fusion rebuilds its 3D view then (no `Present timed out`).

If the 3D view goes black or freezes, copy the log straight away:
`cp ~/fusion-tests/logs/steam-default.log ~/fusion-tests/black-$(date +%H%M).log`.

## Clean up

Keep `GE-Proton11-16-fusionfix` (~1 GB) in `compatibilitytools.d` — it's what Fusion runs on.
Keep `~/fusion-tests/ge-build` only while you may rebuild.

```bash
fusion360 --kill
rm -rf ~/fusion-tests/ge-build ~/fusion-tests/prefix-fix ~/fusion-tests/logs
podman rmi registry.gitlab.steamos.cloud/proton/steamrt4/sdk/x86_64:4.0.20260714.251823-0
podman image prune      # only unused images; leaves your other containers alone
```

Don't use `podman system prune`: it also removes stopped containers, such as Paperless when it isn't
running. `~/.ccache` (about 2 GB) speeds up a rebuild; delete it with `rm -rf ~/.ccache` when done.

When GE-Proton releases a version with the fix, delete the build
(`rm -rf ~/.local/share/Steam/compatibilitytools.d/GE-Proton11-16-fusionfix`) and move
`PROTON_RELEASE` in `bin/fusion360` and `bin/fusion360-check` to that version.
