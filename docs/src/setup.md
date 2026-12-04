# Setup

## 1. Prerequisites

| Need | Check |
|---|---|
| Fedora 44, RPM Fusion free + nonfree | `dnf repolist \| grep rpmfusion` |
| NVIDIA driver working | `nvidia-smi` shows the RTX 4060 |
| A mouse with a clickable wheel (middle button) | `sudo libinput debug-events` shows `BTN_MIDDLE` when pressing the wheel |
| Autodesk account with a Fusion licence | — |
| ~15 GB free disk space | `df -h ~` |

Install the packages (no Steam needed):

```bash
sudo dnf --enable-repo=updates install xorg-x11-drv-nvidia-libs.i686 curl git make python3
```

`--enable-repo=updates` matters if you keep Fedora's Updates repo switched off: the 32-bit
NVIDIA libraries must match the 64-bit versions installed from Updates.

## 2. GE-Proton11-16

GE-Proton 11 releases have the architecture in the file and folder names (`-x86_64`).
It goes in `~/.local/share/Steam/compatibilitytools.d` — just the folder umu searches;
Steam itself isn't needed:

```bash
cd /tmp
curl -LO https://github.com/GloriousEggroll/proton-ge-custom/releases/download/GE-Proton11-16/GE-Proton11-16-x86_64.tar.gz
curl -LO https://github.com/GloriousEggroll/proton-ge-custom/releases/download/GE-Proton11-16/GE-Proton11-16-x86_64.sha512sum
sha512sum -c GE-Proton11-16-x86_64.sha512sum
mkdir -p ~/.local/share/Steam/compatibilitytools.d
tar -xf GE-Proton11-16-x86_64.tar.gz -C ~/.local/share/Steam/compatibilitytools.d/
```

**umu-launcher** runs Proton inside the Steam Linux Runtime container, like Steam does — the
launcher uses it for every start. Build it as a single file in `~/.local/bin` (needs only
Python, git, make):

```bash
mkdir -p ~/src && cd ~/src
git clone https://github.com/Open-Wine-Components/umu-launcher.git
cd umu-launcher
git checkout "$(git describe --tags --abbrev=0)"    # latest release, not the dev branch
./configure.sh --user-install
make install
umu-run --help
```

The first `umu-run` downloads the Steam Linux Runtime (several hundred MB) into
`~/.local/share/umu`.

## 3. Install Fusion with umu

Download the **Client Downloader** (not "Fusion Admin Install") and run it with umu into a new
prefix, `~/.local/share/fusion360`:

```bash
curl -fL 'https://dl.appstreaming.autodesk.com/production/installers/Fusion%20Client%20Downloader.exe' \
  -o ~/Downloads/fusion-client-downloader.exe

unset LD_LIBRARY_PATH
WINEPREFIX=~/.local/share/fusion360 \
PROTONPATH=~/.local/share/Steam/compatibilitytools.d/GE-Proton11-16-x86_64 \
GAMEID=umu-default \
WINEDLLOVERRIDES="mscoree,mshtml,webview2=disabled" \
umu-run ~/Downloads/fusion-client-downloader.exe --quiet
```

- First the runtime download, then Fusion (a few GB) — about half an hour, often silent.
  **Don't press Ctrl+C.**
- When Fusion opens, **don't sign in** (web components are disabled for the install). Close it,
  or `pkill -f Fusion360.exe`.
- Check: `find ~/.local/share/fusion360 -name Fusion360.exe -path '*webdeploy*'` finds one file.

## 4. Install this project

From this repo's folder:

```bash
mkdir -p ~/.config/fusion360-proton
echo ~/.local/share/fusion360 > ~/.config/fusion360-proton/prefix

./install.sh
fusion360-check        # all [ OK ]; graphics driver "not set yet" is expected
```

## 5. First start and sign-in

```bash
fusion360
```

- The launcher sees that Fusion has never run in this prefix and starts it on the **Intel GPU**
  (prints `first start - using the Intel GPU for sign-in`). On NVIDIA, Fusion's sign-in window
  crashes GNOME Shell (NVIDIA → Intel frame hand-off, see [Troubleshooting](troubleshooting.md)).
- Click **Sign In** and log in in the browser; it hands back automatically (the sign-in link
  uses the same mode and GPU as the running Fusion).
- Nothing to set for graphics: from the second start the launcher puts Fusion on **OpenGL**
  (check: *Preferences → General → Graphics driver*).
- Close Fusion and run `fusion360 --kill` (Fusion is single-instance; the Intel session would
  be reused). From now on `fusion360` starts on NVIDIA, signed in.
- With Fusion open, `fusion360-check` should say *Fusion is running on the NVIDIA GPU*.

If Fusion asks you to sign in again later (signed out, login expired), do it on the Intel GPU:
`fusion360 --kill`, `FUSION_GPU=intel fusion360`, sign in, close, `fusion360 --kill`.

## Daily use

| Command | Does |
|---|---|
| `fusion360` / menu entry | start Fusion (native Wayland) |
| `FUSION_GPU=intel fusion360` | start on the Intel GPU (sign-in again; slower 3D) |
| `FUSION_WAYLAND=0 fusion360` | XWayland mode (emergency fallback, not used automatically) |
| `FUSION_QT_FONTENGINE=native fusion360` | Qt's default text engine (to compare clipped text) |
| `fusion360 --winecfg` | Wine settings |
| `fusion360 --winetricks <verbs>` | install Windows components/fonts into the prefix |
| `fusion360 --kill` | stop a hung Fusion |
| `fusion360-check` | find what's broken |

Keep `~/.local/share/fusion360` — that's your Fusion install. Start `fusion360` from a terminal
without an active Python venv, or use the menu entry (the launcher clears `LD_LIBRARY_PATH`).
