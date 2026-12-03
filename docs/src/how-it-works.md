# How it works

## The two phases

```text
Install (once):  Steam → GE-Proton11-16 → Fusion downloader → Wine prefix with Fusion → save prefix path
Daily:           menu icon → fusion360 → proton run → Fusion
```

Steam is only used to build the prefix. After that `fusion360` does what Steam would:
set the environment and run the newest `Fusion360.exe` with Proton.

## Proton and the prefix

- **Proton** = Wine + DXVK. Translates Windows calls to Linux; not an emulator or VM.
- **GE-Proton11-16 is pinned** in `bin/fusion360` — tested with Fusion and the Wine Wayland driver.
  Test newer releases with `PROTON_VERSION=<new> FUSION_PREFIX=<copy> fusion360` before switching.
- **Prefix** = a fake Windows `C:` drive. The Client Downloader installs Fusion **per user**:

```text
~/.local/share/Steam/steamapps/compatdata/<id>/pfx/drive_c/
  users/steamuser/AppData/Local/Autodesk/webdeploy/production/<hash>/Fusion360.exe
```

Each Fusion update adds a new `<hash>` folder, so the launcher picks the newest.

## The launcher (`bin/fusion360`), top to bottom

1. **Settings** — `PROTON_VERSION`, `STEAMROOT`, `PREFIX_FILE`. `PROTON_VERSION` and
   `FUSION_PREFIX` can be overridden per run for experiments.
2. **Proton env** — `STEAM_COMPAT_*` (so Proton runs without Steam) + the original guide's
   Fusion fixes (`PROTON_USE_WINED3D=0`, `DXVK_ASYNC=1`, `NO_AT_BRIDGE=1`, `bcp47langs` override).
3. **NVIDIA env** — see below.
4. **Argument** — `--winecfg`, `--kill`, `adskidmgr:*` → Identity Manager, else force OpenGL and start Fusion.
5. **`proton run`** the chosen exe.

`install.sh` copies the scripts to `~/.local/bin`, writes the `.desktop` files, registers the
sign-in link handlers and extracts Fusion's icon.

## NVIDIA GPU (hybrid laptop)

By default apps run on the Intel iGPU and the RTX sleeps (`nvidia-smi`: `Disp.A Off`, `P8`).
PRIME render offload sends Fusion to the RTX:

```bash
__NV_PRIME_RENDER_OFFLOAD=1          # render on NVIDIA
__GLX_VENDOR_LIBRARY_NAME=nvidia     # OpenGL
__VK_LAYER_NV_optimus=NVIDIA_only    # Vulkan
DXVK_FILTER_DEVICE_NAME=NVIDIA       # DirectX 11 via DXVK
```

The menu entry also sets `PrefersNonDefaultGPU=true`.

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
To test DirectX 11 anyway: `FUSION_OPENGL=0 fusion360`.

## Wayland

Fusion runs with **Wine's native Wayland driver** (`PROTON_ENABLE_WAYLAND=1`, on by default).
XWayland mode is kept as a fallback: `FUSION_WAYLAND=0 fusion360`.

| | Native Wayland (default) | XWayland (fallback) |
|---|---|---|
| How it draws | Wine Wayland driver | Wine X11 driver → XWayland |
| Boxes outside Fusion | none (pop-ups belong to the window) | yes (pop-ups escape as X11 windows) |
| Moving between screens | works | awkward (Super+Shift+←/→) |
| Window frame | Windows-style title bar (GNOME doesn't draw frames for Wayland apps) | GNOME / Wine |
| Known issue | 3D view black for a while on resize and on "+"; recovers on its own | slower start with GE-Proton 11 |

Both use OpenGL; DirectX 11 has the same resize problem in Wayland mode.
GE-Proton10-32 was tested too: its Wayland mode showed a black Home tab, so this project uses the 11 series.

**Workaround for the resize issue:** keep Fusion maximised (Super+↑) and give it a moment after "+".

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

`install.sh` registers the handlers. Sign in from `fusion360`, not from the Steam install session.
