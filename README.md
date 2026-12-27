# Fusion 360 on Fedora (GNOME · Wayland · NVIDIA)

Run Autodesk Fusion on Fedora with umu-launcher, GE-Proton and Wine's native Wayland driver, on
an NVIDIA GPU. No Steam needed. Stable enough for daily use, but an unsupported workaround:
updates can break it.

Tested on Fedora 44, GNOME 50, NVIDIA RTX 4060 laptop (discrete and hybrid mode), GE-Proton11-20.

## Install

**1. Packages** (needs RPM Fusion and a working NVIDIA driver):

```bash
sudo dnf install xorg-x11-drv-nvidia-libs.i686 curl git make python3
```

**2. GE-Proton** (11-20 or later: it has the Wayland and hybrid-GPU fixes for Fusion):

```bash
V=GE-Proton11-20
mkdir -p ~/.local/share/Steam/compatibilitytools.d && cd /tmp
curl -LO https://github.com/GloriousEggroll/proton-ge-custom/releases/download/$V/$V-x86_64.tar.gz
tar -xf $V-x86_64.tar.gz -C ~/.local/share/Steam/compatibilitytools.d/
```

**3. umu-launcher:**

```bash
git clone https://github.com/Open-Wine-Components/umu-launcher.git ~/src/umu-launcher
cd ~/src/umu-launcher && git checkout "$(git describe --tags --abbrev=0)"
./configure.sh --user-install && make install
```

**4. Fusion** (about half an hour, often silent; when Fusion opens, close it without signing in):

```bash
V=GE-Proton11-20
curl -fL 'https://dl.appstreaming.autodesk.com/production/installers/Fusion%20Client%20Downloader.exe' \
  -o ~/Downloads/fusion-client-downloader.exe
WINEPREFIX=~/.local/share/fusion360 GAMEID=umu-default \
PROTONPATH=~/.local/share/Steam/compatibilitytools.d/$V-x86_64 \
WINEDLLOVERRIDES="mscoree,mshtml,webview2=disabled" \
umu-run ~/Downloads/fusion-client-downloader.exe --quiet
```

**5. This project** (from the repo folder):

```bash
mkdir -p ~/.config/fusion360-proton
echo ~/.local/share/fusion360 > ~/.config/fusion360-proton/prefix
./install.sh
fusion360-check
```

**6. Sign in:** run `fusion360`, click **Sign In** and log in in the browser, then close Fusion.
From then on, start it from the menu or with `fusion360`. A "sign-in failed" dialog may appear
afterwards: ignore it, Fusion is signed in.

## Use

| Command | Does |
|---|---|
| `fusion360` / menu entry | start Fusion |
| `fusion360 --kill` | stop a hung Fusion |
| `fusion360-check` | find what's broken |
| `fusion360 --winecfg` / `--winetricks <verbs>` | Wine settings / components |
| `FUSION_WAYLAND=0 fusion360` | XWayland fallback |
| `FUSION_GPU=igpu` / `nvidia fusion360` | choose the GPU (hybrid laptops) |

Run only one Fusion at a time: a second one fails with "Unable to sign in".

**New GE-Proton release:** install it as in step 2, then pull the latest version of this project:

```bash
git pull && ./install.sh
```

If the project hasn't moved to that release yet, set `PROTON_RELEASE` yourself in `bin/fusion360`
and `bin/fusion360-check`, then run `./install.sh`.

**Remove old GE-Proton versions:** start Fusion once on the new release first, then list what's
installed:

```bash
ls ~/.local/share/Steam/compatibilitytools.d/
```

Remove the ones you no longer need, using the name exactly as listed:

**e.g.**
```bash
rm -rf ~/.local/share/Steam/compatibilitytools.d/GE-Proton11-19-x86_64
```

Keep the version set in `PROTON_RELEASE`, and any that Steam games still use.

## Status

- **Works:** design, 3D view, sign-in, both GPU modes on hybrid laptops (no BIOS change needed
  since GE-Proton11-19), + → New Design.
- **Drawings** (+ → New Drawing) work since GE-Proton11-20. On older releases, AutoCAD's Dynamic
  Input box opens in the middle of the screen and takes the mouse.
- The launcher sets two settings for drawings (Fusion can't detect Wine, DirectX 12 capped at
  feature level 11_0): why and how to undo in `drawings.md` on the docs branch.

Other distros, KDE, AMD/Intel GPUs: untested; for non-NVIDIA GPUs, remove the NVIDIA variables
from `bin/fusion360`. How it works, troubleshooting and the fixes sent to GE-Proton are on the
[docs branch](https://github.com/ulrieg/fusion360-proton-fedora/tree/docs).

## Credits

- **coolio986:** this project is based on
  [Fusion-360-on-Fedora-43-Wayland-with-KDE-Plasma](https://github.com/coolio986/Fusion-360-on-Fedora-43-Wayland-with-KDE-Plasma).
- **Cryinkfly** and contributors:
  [Autodesk-Fusion-360-on-Linux](https://codeberg.org/cryinkfly/Autodesk-Fusion-360-on-Linux)
  
License: GPL-3.0, see [LICENSE](LICENSE).
