# Fusion 360 on Fedora 44 (GNOME · Wayland · NVIDIA hybrid laptop)

Run Autodesk Fusion on Fedora 44 Workstation with GE-Proton11-16 and Wine's native Wayland
driver, on the NVIDIA GPU of a hybrid laptop.

> **Glitches in native Wayland mode?** The `ge-proton-fix` branch has fixes for the main
> ones: the 3D view turning black after moving, resizing or opening a dialog, Fusion freezing
> when its window moves to another screen, and the 3D view freezing after closing a changed
> design. They come as three Wine patches with step-by-step instructions to build a patched
> GE-Proton (see `docs/src/ge-proton-patch.md` on that branch). The fixes have been reported
> to GE-Proton; once a release includes them, this branch won't be needed.

> **Unsupported workaround.** Updates can break it — the docs explain how to find and fix what broke.

> **Keep Fusion maximised.** Maximise the window (Super+↑) and don't move or resize it while you
> work — then the 3D view stays visible. Moving, resizing or un-maximising it can turn the 3D view
> black (a Wine Wayland bug); switch to another design tab and back to get it back.

```text
RTX 4060 → NVIDIA driver → umu-launcher → GE-Proton11-16 → Wine prefix → Fusion → Wine Wayland driver → GNOME
```

## Documentation

| Page | Contents |
|---|---|
| [Introduction](docs/src/introduction.md) | status, changes from the original guide |
| [Setup](docs/src/setup.md) | prerequisites, install, first start, daily use |
| [How it works](docs/src/how-it-works.md) | prefix, launcher, NVIDIA, graphics, Wayland, sign-in |
| [Troubleshooting & maintenance](docs/src/troubleshooting.md) | known problems, safe testing, git, fix log |

Read as a book: `sudo dnf install mdbook && mdbook serve docs --open`.
Diagrams: `docs/how-it-works.drawio`. Open issues: [TODO.md](TODO.md).

## Quick reference

```bash
./install.sh          # install/refresh launcher, menu entry, sign-in handler, icon
fusion360             # start Fusion (native Wayland)
FUSION_GPU=intel fusion360   # Intel GPU (sign in again)
fusion360 --winecfg   # Wine settings
fusion360 --kill      # stop a hung Fusion
fusion360-check       # find what's broken
```

## Layout

```text
bin/fusion360            launcher
bin/fusion360-check      health check
applications/*.desktop   menu entry + adsk:// / adskidmgr:// handler (templates)
install.sh               installs the above into ~/.local
docs/                    mdBook, diagrams
TODO.md                  open issues and next steps
```

## Acknowledgements

Based on **coolio986's** [Fusion-360-on-Fedora-43-Wayland-with-KDE-Plasma](https://github.com/coolio986/Fusion-360-on-Fedora-43-Wayland-with-KDE-Plasma)
(GPL-3.0). Changes are listed in the [Introduction](docs/src/introduction.md).

## License

GPL-3.0 — see [LICENSE](LICENSE).