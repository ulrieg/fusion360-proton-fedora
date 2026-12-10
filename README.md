# Fusion 360 on Fedora (GNOME · Wayland · NVIDIA)

Run Autodesk Fusion on Fedora with umu-launcher, GE-Proton and Wine's native Wayland driver, on
an NVIDIA GPU. No Steam needed. Stable enough for daily use, but an unsupported workaround:
updates can break it.

Tested on Fedora 44, GNOME 50, NVIDIA RTX 4060 laptop, GE-Proton11-17.

## Install

**1. Packages** (needs RPM Fusion and a working NVIDIA driver):

```bash
sudo dnf install xorg-x11-drv-nvidia-libs.i686 curl git make python3
```

On a hybrid laptop (NVIDIA + Intel/AMD), set the BIOS GPU mode to **Discrete**. In hybrid mode
`fusion360` still renders on NVIDIA (fastest 3D), but GNOME runs on the integrated GPU. Windows
drawn by a helper process (drawings, the sign-in page) reach GNOME as buffers in NVIDIA's VRAM,
which the integrated GPU can't read, so GNOME crashes. A fix for GE-Proton is in progress.
No Discrete option? Use `FUSION_GPU=igpu fusion360`: no crash, but slower 3D.

**2. GE-Proton** (11-17 or later, it has the native Wayland fixes for Fusion):

```bash
V=GE-Proton11-17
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
curl -fL 'https://dl.appstreaming.autodesk.com/production/installers/Fusion%20Client%20Downloader.exe' \
  -o ~/Downloads/fusion-client-downloader.exe
WINEPREFIX=~/.local/share/fusion360 GAMEID=umu-default \
PROTONPATH=~/.local/share/Steam/compatibilitytools.d/GE-Proton11-17-x86_64 \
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
From then on, start it from the menu or with `fusion360`.

- A "sign-in failed" dialog may appear afterwards: ignore it, Fusion is signed in.
- Hybrid mode only: signing in on NVIDIA can crash GNOME, so the launcher does the first
  sign-in on the integrated GPU automatically (same cause as above).

## Use

| Command | Does |
|---|---|
| `fusion360` / menu entry | start Fusion |
| `fusion360 --kill` | stop a hung Fusion |
| `fusion360-check` | find what's broken |
| `fusion360 --winecfg` / `--winetricks <verbs>` | Wine settings / components |
| `FUSION_WAYLAND=0 fusion360` | XWayland fallback |
| `FUSION_GPU=igpu` / `nvidia fusion360` | choose the GPU (hybrid laptops; `igpu` = Intel or AMD) |

**Drawings** (+ → New Drawing) work: the launcher sets `HideWineExports` in the prefix once and
`VKD3D_FEATURE_LEVEL=11_0` on every start. Trade-offs: Fusion can no longer detect that it runs
on Wine (Autodesk's own Wine workarounds are off), and DirectX 12 is capped at feature level 11_0.
Why, and how to undo: `drawings.md` on the docs branch.

Closing Fusion ends all its background processes after about 10 seconds. Logs of menu starts:
`~/.cache/fusion360-proton/launch.log`.

**New GE-Proton release:** install it as in step 2, set `PROTON_RELEASE` in `bin/fusion360` and
`bin/fusion360-check`, then run `./install.sh`.

**Other distros, KDE, AMD/Intel GPUs:** untested, but umu-launcher and GE-Proton aren't
Fedora-specific. For non-NVIDIA GPUs, remove the NVIDIA variables from `bin/fusion360`.

Detailed documentation (how it works, troubleshooting, fix log) is on the
[docs branch](https://github.com/ulrieg/fusion360-proton-fedora/tree/docs).

## Credits

Based on **coolio986's**
[Fusion-360-on-Fedora-43-Wayland-with-KDE-Plasma](https://github.com/coolio986/Fusion-360-on-Fedora-43-Wayland-with-KDE-Plasma).
License: GPL-3.0, see [LICENSE](LICENSE).
