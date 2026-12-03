# How it works

## The two phases

```text
Install (once):  Steam → GE-Proton10-32 → Fusion downloader → Wine prefix with Fusion → save prefix path
Daily:           menu icon → fusion360 → proton run → Fusion
```

Steam is only used to build the prefix. After that `fusion360` does what Steam would:
set the environment and run the newest `Fusion360.exe` with Proton.

## Proton and the prefix

- **Proton** = Wine + DXVK. Translates Windows calls to Linux; not an emulator or VM.
- **GE-Proton10-32 is pinned** — the version the original guide was proven on. Upgrade on a branch.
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
4. **Argument** — `--winecfg`, `--kill`, `adskidmgr:*` → Identity Manager, else Fusion.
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

Start with OpenGL; try DirectX 11 if the view is black or misbehaves.
**White flashes:** Ctrl+Alt+N (show/hide navigation bar) forces a redraw; keeping the bar
hidden avoids them. Navigate with the mouse and the ViewCube instead.

## Wayland

The desktop stays Wayland; Fusion runs under **XWayland** automatically.
Proton's native Wayland mode (`PROTON_ENABLE_WAYLAND=1`) was tested: **black 3D view** — not used.

Wine window settings (`fusion360 --winecfg` → *Graphics*) on GNOME:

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
