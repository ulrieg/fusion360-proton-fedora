# How it works

## The two phases

```text
Install (once):  umu-run → GE-Proton11-16 → Fusion downloader → Wine prefix with Fusion → save prefix path
Daily:           menu icon → fusion360 → umu-run → Steam Linux Runtime → Proton → Fusion
```

No Steam: **umu-launcher** does what Steam does — download the **Steam Linux Runtime** (a
container with the libraries Proton is built for), run Proton inside it and apply Proton's
per-app fixes. GE-Proton officially supports running outside Steam only this way.

## Proton and the prefix

- **Proton** = Wine + DXVK. Translates Windows calls to Linux; not an emulator or VM.
- **GE-Proton11-16 is pinned** in `bin/fusion360` — tested with Fusion and the Wine Wayland driver.
  Test newer releases with `PROTON_VERSION=<new> FUSION_PREFIX=<copy> fusion360` before switching.
- **Prefix** = a fake Windows `C:` drive. The Client Downloader installs Fusion **per user**:

```text
~/.local/share/fusion360/drive_c/
  users/steamuser/AppData/Local/Autodesk/webdeploy/production/<hash>/Fusion360.exe
```

umu adds a link `pfx -> .`, so the Steam-style path `<prefix>/pfx/drive_c` works too. `find`
doesn't follow a link it starts from, so the scripts always search from `pfx/drive_c`.

Each Fusion update adds a new `<hash>` folder, so the launcher picks the newest.

## The launcher (`bin/fusion360`), top to bottom

1. **Settings** — `PROTON_VERSION`, `PROTON_DIR`, `PREFIX_FILE`. `PROTON_VERSION` and
   `FUSION_PREFIX` can be overridden per run for experiments.
2. **umu env** — `WINEPREFIX` (folder containing `pfx/`), `PROTONPATH`, `GAMEID=umu-default`,
   plus the original guide's Fusion fixes (`PROTON_USE_WINED3D=0`, `DXVK_ASYNC=1`,
   `NO_AT_BRIDGE=1`, `bcp47langs` override) and Wayland mode.
3. **NVIDIA env** — see below (no EGL override: the runtime sets up the NVIDIA driver itself).
4. **Argument** — `--winecfg`, `--winetricks`, `--kill`, `adskidmgr:*` → Identity Manager,
   else force OpenGL and start Fusion.
5. **`umu-run`** the chosen exe.

`install.sh` copies the scripts to `~/.local/bin`, writes the `.desktop` files, registers the
sign-in link handlers and extracts Fusion's icon.

## NVIDIA GPU (hybrid laptop)

By default apps run on the Intel iGPU and the RTX sleeps (`nvidia-smi`: `Disp.A Off`, `P8`).
PRIME render offload sends Fusion to the RTX:

```bash
__NV_PRIME_RENDER_OFFLOAD=1          # render on NVIDIA
__GLX_VENDOR_LIBRARY_NAME=nvidia     # OpenGL (GLX)
__VK_LAYER_NV_optimus=NVIDIA_only    # Vulkan
DXVK_FILTER_DEVICE_NAME=NVIDIA       # DirectX 11 via DXVK
```

The menu entry also sets `PrefersNonDefaultGPU=true`.

`FUSION_GPU=intel fusion360` runs Fusion on the Intel iGPU instead. Wayland mode draws through
EGL, and NVIDIA's EGL is picked even without the PRIME variables, so Intel mode also sets
`__EGL_VENDOR_LIBRARY_FILENAMES=…/50_mesa.json` (EGL sees only Mesa). Check with `nvidia-smi`:
no `Fusion360.exe`.

## Graphics

```text
OpenGL      → Wine OpenGL   ─┐
DirectX 11  → DXVK → Vulkan ─┴→ NVIDIA driver
```

**Use OpenGL.** In DirectX 11 mode Fusion hands rendered images between its components
through *shared textures* (with keyed mutexes). Under Proton these hand-offs fail — the log
fills with `Failed to open shared NT handle` / `OpenSharedResource1: Failed to query resource` —
and the 3D view shows white frames. OpenGL doesn't use that path.

The launcher enforces it: before each start it sets `driverOptionId` to `VirtualDeviceGLCore` in
`AppData/Roaming/Autodesk/Neutron Platform/Options/NMachineSpecificOptions.xml` (a UTF-16 file).
A fresh install has no such line (Fusion writes it only after a change in Preferences), so the
launcher adds it, inside `<BootstrapOptionsGroup>`. The previous file is kept as `.bak`.
To test DirectX 11 anyway: `FUSION_OPENGL=0 fusion360`.

## Text (Qt font engine)

Fusion's interface is Qt 6. On Windows, Qt draws text with DirectWrite; Wine's DirectWrite
gives slightly wrong measurements, and the first letter of bold text (tooltip titles such as
*Press Pull*) is cut off. The launcher sets `QT_QPA_PLATFORM=windows:fontengine=freetype`,
so Qt draws text with its own FreeType engine. That fixes the bold titles; a few other
letters (O, T) can still be clipped. Fonts didn't matter: corefonts and a Segoe UI stand-in
(Selawik) changed nothing; the GDI engine (`FUSION_QT_FONTENGINE=gdi`) neither.
To compare: `FUSION_QT_FONTENGINE=native fusion360`.

## Wayland

Fusion runs with **Wine's native Wayland driver** (`PROTON_ENABLE_WAYLAND=1`, on by default).
XWayland mode is kept as an emergency fallback (`FUSION_WAYLAND=0 fusion360`), never chosen automatically.

The launcher picks the GPU and mode itself:
- **first start** (Fusion's options file doesn't exist yet) → native Wayland on the **Intel GPU**,
  because Fusion's sign-in window on NVIDIA crashes GNOME Shell (see Troubleshooting);
- **sign-in link** (`adskidmgr://`) → the same mode and GPU as the running Fusion (one Wine session);
- **everything else** → native Wayland on NVIDIA.

| | Native Wayland (default) | XWayland (emergency fallback) |
|---|---|---|
| How it draws | Wine Wayland driver | Wine X11 driver → XWayland |
| Boxes outside Fusion | none (pop-ups belong to the window) | yes (pop-ups escape as X11 windows) |
| Moving between screens | works | awkward (Super+Shift+←/→) |
| Window frame | Windows-style title bar (GNOME doesn't draw frames for Wayland apps) | GNOME / Wine |
| Known issue | 3D view black after move/resize/dialogs, frozen after closing a changed design, pop-up freeze (fixed by the [patched GE-Proton](ge-proton-patch.md)); "+" (new design) dims the whole window black | slower start with GE-Proton 11 |

Both use OpenGL; DirectX 11 has the same black 3D view in Wayland mode.
GE-Proton10-32 was tested too: its Wayland mode showed a black Home tab, so this project uses the 11 series.

**Black 3D view:** Wine stacked the surfaces of Fusion's child windows in the wrong order, so the
full-window UI covered the 3D view — see [Patched GE-Proton](ge-proton-patch.md). With the
official release: switch to another design tab and back.

**"+" (new design):** Fusion dims its window with a 30 % transparent layer and opens "What do you
want to create?" without an owner window. GNOME doesn't offer `wp_alpha_modifier_v1`, which Wine
needs for a window's transparency, so the layer is drawn opaque (black); and the dialog opens as an
unrelated window, often on the other screen, behind. Find it with the Activities overview.

**The Windows-style title bar and thin white border** are drawn by Wine's Wayland driver itself.
GNOME (mutter) doesn't do server-side decorations, so every Wayland app has to draw its own
frame; the winecfg option "Allow the window manager to decorate the windows" only works on
XWayland (tested: no effect in Wayland mode). There's no switch to turn Wine's frame off yet —
known upstream: Wine bugs [56726](https://bugs.winehq.org/show_bug.cgi?id=56726) and
[58271](https://bugs.winehq.org/show_bug.cgi?id=58271). Keep the winecfg option **on** for the
XWayland fallback.

Wine window settings for XWayland mode (`fusion360 --winecfg` → *Graphics*):

| Setting | Value |
|---|---|
| Decorate the windows | on |
| Control the windows | on (original KDE guide used off) |
| Virtual desktop | off |

## Sign-in

```text
Fusion: Sign In → xdg-open → browser login → adskidmgr:// link
  → fusion360-uri.desktop → fusion360 <link> → AdskIdentityManager.exe → signed in
```

`install.sh` registers the handlers. Sign in from `fusion360`, not from the install session.

The link starts a **second** `umu-run` while Fusion is running. umu's default Proton verb,
`waitforexitandrun`, would wait for the running Wine session to end — so the sign-in would hang.
For `adskidmgr:` links the launcher sets `PROTON_VERB=runinprefix`, which runs alongside it.
