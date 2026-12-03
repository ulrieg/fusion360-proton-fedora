# Introduction

This project is adapted from **coolio986's** guide
[Fusion-360-on-Fedora-43-Wayland-with-KDE-Plasma](https://github.com/coolio986/Fusion-360-on-Fedora-43-Wayland-with-KDE-Plasma)
(GPL-3.0), which worked out the Steam + GE-Proton10-32 recipe, launch options, sign-in
handlers and Wine window settings.

It runs **Autodesk Fusion** on **Fedora 44 Workstation (GNOME, Wayland)** on a hybrid laptop
(Intel iGPU + **NVIDIA RTX 4060**), using **GE-Proton**. Fusion runs on the NVIDIA GPU; the
desktop stays on Wayland.

> **Unsupported workaround.** Autodesk doesn't support Linux. Fusion, Proton, driver or
> Fedora updates can break it — [Troubleshooting](troubleshooting.md) covers how to fix it.

```text
RTX 4060 → NVIDIA driver → Steam (install only) → GE-Proton10-32 → Wine prefix → Fusion → XWayland → GNOME
```

## Changes from the original guide

| Original | This project |
|---|---|
| Fedora 43, KDE Plasma | Fedora 44, GNOME |
| Two launchers (Fusion + Identity Manager) | One `fusion360` launcher |
| Fixed path to Fusion's folder | Finds the newest Fusion version after updates |
| No GPU selection | Forces the NVIDIA GPU (PRIME offload) |
| Manual checks and copying | `fusion360-check` health check, `install.sh` |
| — | Per-run overrides for testing other Proton builds or prefixes |

## Status

| Works | Known issues |
|---|---|
| Install, sign-in, modelling | White flashes in the 3D view (workaround: hide the navigation bar) |
| Runs on the NVIDIA GPU | Small Fusion windows/boxes showing over other apps |
| Launch from the app menu | Occasional freezes |

Open issues and next steps are in `TODO.md` at the repo root.

## See also

[cryinkfly/Autodesk-Fusion-360-on-Linux](https://codeberg.org/cryinkfly/Autodesk-Fusion-360-on-Linux) ·
[GE-Proton](https://github.com/GloriousEggroll/proton-ge-custom) ·
[umu-launcher](https://github.com/Open-Wine-Components/umu-launcher)
