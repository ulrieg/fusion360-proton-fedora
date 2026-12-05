# Introduction

This project is adapted from **coolio986's** guide
[Fusion-360-on-Fedora-43-Wayland-with-KDE-Plasma](https://github.com/coolio986/Fusion-360-on-Fedora-43-Wayland-with-KDE-Plasma)
(GPL-3.0), which worked out the Steam + GE-Proton10-32 recipe, launch options, sign-in
handlers and Wine window settings.

It runs **Autodesk Fusion** on **Fedora 44 Workstation (GNOME, Wayland)** on a hybrid laptop
(Intel iGPU + **NVIDIA RTX 4060**), using **GE-Proton 11** with Wine's native Wayland driver. Fusion runs on the NVIDIA GPU.

> **Unsupported workaround.** Autodesk doesn't support Linux. Fusion, Proton, driver or
> Fedora updates can break it — [Troubleshooting](troubleshooting.md) covers how to fix it.

```text
RTX 4060 → NVIDIA driver → umu-launcher → GE-Proton11-16 → Wine prefix → Fusion → Wine Wayland driver → GNOME
```

## Changes from the original guide

| Original | This project |
|---|---|
| Fedora 43, KDE Plasma | Fedora 44, GNOME |
| GE-Proton10-32 on XWayland | GE-Proton11-16, native Wayland only (sign-in on the Intel GPU) |
| Two launchers (Fusion + Identity Manager) | One `fusion360` launcher |
| Steam for install and launch | No Steam: umu-launcher for both |
| Fixed path to Fusion's folder | Finds the newest Fusion version after updates |
| No GPU selection | Forces the NVIDIA GPU (PRIME offload) |
| Manual checks and copying | `fusion360-check` health check, `install.sh` |
| — | Per-run overrides for testing other Proton builds or prefixes |

## Status

| Works | Known issues |
|---|---|
| Install, sign-in, modelling (OpenGL, forced by the launcher) | DirectX 11: white flashes — not used |
| Runs on the NVIDIA GPU, native Wayland: no boxes, multi-screen | 3D view black after move/resize/dialogs or frozen after closing a changed design, pop-up freeze — fixed with a [patched GE-Proton](ge-proton-patch.md) |
| | "+" (new design): whole window black, dialog on the other screen |
| Sign-in on the Intel GPU (`FUSION_GPU=intel`) | Sign-in on NVIDIA crashes GNOME Shell — avoided automatically |

Open issues and next steps are in `TODO.md` at the repo root.

## See also

[cryinkfly/Autodesk-Fusion-360-on-Linux](https://codeberg.org/cryinkfly/Autodesk-Fusion-360-on-Linux) ·
[GE-Proton](https://github.com/GloriousEggroll/proton-ge-custom) ·
[umu-launcher](https://github.com/Open-Wine-Components/umu-launcher)
