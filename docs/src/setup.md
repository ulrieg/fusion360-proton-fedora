# Setup

## 1. Prerequisites

| Need | Check |
|---|---|
| Fedora 44, RPM Fusion free + nonfree | `dnf repolist \| grep rpmfusion` |
| NVIDIA driver working | `nvidia-smi` shows the RTX 4060 |
| Autodesk account with a Fusion licence | — |
| ~15 GB free disk space | `df -h ~` |

Install the packages (native Steam, **not** the Flatpak):

```bash
sudo dnf --enable-repo=updates install \
  xorg-x11-drv-nvidia-libs.i686 steam wine winetricks curl git
```

`--enable-repo=updates` matters if you keep Fedora's Updates repo switched off: the 32-bit
packages must match the 64-bit versions installed from Updates.

Open Steam once, sign in, let it update, then quit it (`steam -shutdown`).

## 2. GE-Proton11-16

GE-Proton 11 releases have the architecture in the file and folder names (`-x86_64`):

```bash
cd /tmp
curl -LO https://github.com/GloriousEggroll/proton-ge-custom/releases/download/GE-Proton11-16/GE-Proton11-16-x86_64.tar.gz
curl -LO https://github.com/GloriousEggroll/proton-ge-custom/releases/download/GE-Proton11-16/GE-Proton11-16-x86_64.sha512sum
sha512sum -c GE-Proton11-16-x86_64.sha512sum
mkdir -p ~/.steam/steam/compatibilitytools.d
tar -xf GE-Proton11-16-x86_64.tar.gz -C ~/.steam/steam/compatibilitytools.d/
```

Restart Steam afterwards (`steam -shutdown`, start again) or it won't appear in the dropdown.

## 3. Install Fusion through Steam

Download the **Client Downloader** (not "Fusion Admin Install"):

```bash
mkdir -p ~/fusion-test
curl -fL 'https://dl.appstreaming.autodesk.com/production/installers/Fusion%20Client%20Downloader.exe' \
  -o ~/fusion-test/fusion-client-downloader.exe
```

In Steam:

1. *Add a Non-Steam Game* → `~/fusion-test/fusion-client-downloader.exe`
2. *Properties → Compatibility* → force **GE-Proton11-16**
3. *Launch Options*:
   ```text
   PROTON_LOG=1 PROTON_DUMP_DEBUG_COMMANDS=1 WINEDLLOVERRIDES="mscoree,mshtml,webview2=disabled" DXVK_ASYNC=1 NO_AT_BRIDGE=1 %command% --quiet
   ```
4. **Play** and wait several minutes until Fusion opens. **Don't sign in here** — close it
   (`pkill -f Fusion360.exe`). This session has Fusion's web components disabled, so sign-in fails.

## 4. Install this project

```bash
FUSION_EXE="$(find ~/.local/share/Steam/steamapps/compatdata -name Fusion360.exe | head -n1)"
mkdir -p ~/.config/fusion360-proton
echo "${FUSION_EXE%%/pfx/*}" > ~/.config/fusion360-proton/prefix

./install.sh
fusion360-check        # every line should be [ OK ]
```

## 5. First start and sign-in (XWayland mode)

Do the first start and the sign-in in **XWayland mode** — in native Wayland mode these crashed
GNOME Shell (whole session logged out):

```bash
FUSION_WAYLAND=0 fusion360
```

- The first start outside Steam is silent for a minute or two while Proton updates the
  prefix. **Don't press Ctrl+C.**
- Click **Sign In** and log in in the browser; it hands back automatically.
- *Preferences → General → Graphics driver* → **OpenGL** once. A fresh install has no setting
  until you change it; after that the launcher keeps it on OpenGL.
- Close Fusion **and** run `fusion360 --kill`. Fusion is single-instance: while the XWayland
  session is still alive, a new `fusion360` just reuses it. After that, plain `fusion360`
  (native Wayland) starts signed in.
- With Fusion open, `fusion360-check` should say *Fusion is running on the NVIDIA GPU*.

**Fonts** (only if text looks broken):

```bash
fusion360 --kill
P=~/.steam/steam/compatibilitytools.d/GE-Proton11-16-x86_64/files/bin
WINE="$P/wine" WINESERVER="$P/wineserver" WINEPREFIX="$(cat ~/.config/fusion360-proton/prefix)/pfx" \
  winetricks -q allfonts gdiplus fontsmooth=rgb
```

## Daily use

| Command | Does |
|---|---|
| `fusion360` / menu entry | start Fusion (native Wayland) |
| `FUSION_WAYLAND=0 fusion360` | start Fusion in XWayland mode (fallback) |
| `fusion360 --winecfg` | Wine settings |
| `fusion360 --kill` | stop a hung Fusion |
| `fusion360-check` | find what's broken |

Keep Steam installed and never delete the `compatdata/<id>` folder — that's your Fusion install.
