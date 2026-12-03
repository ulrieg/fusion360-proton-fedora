# Troubleshooting & maintenance

## First steps

1. `fusion360-check` — the `[FAIL]` lines name the broken layer.
2. Run `fusion360` in a terminal and read the errors.
3. Proton log (outside Steam it goes to the terminal, so save it with `tee`):
   ```bash
   PROTON_LOG=1 fusion360 2>&1 | tee ~/fusion-run.log
   grep -c 'shared handle' ~/fusion-run.log     # DXVK shared-texture failures
   ```

## Known problems

| Symptom | Fix |
|---|---|
| Steam install: `libheif-ffmpeg … conflicts with libheif … i686` | Updates repo off → `sudo dnf --enable-repo=updates install …` |
| GE-Proton missing in Steam's dropdown | `steam -shutdown`, start Steam again |
| "Your system settings, firewall… preventing sign in" | You signed in from the Steam install session. Close it, use `fusion360` |
| Sign-in doesn't return | `./install.sh`; check `xdg-open` is `/usr/bin/xdg-open`; or `fusion360 'adskidmgr://…'` |
| "Executable not found" | Fusion update moved files — check the `find` path in `bin/fusion360` |
| "Proton not found" | reinstall GE-Proton10-32 or change `PROTON_VERSION` |
| Long silence on first `fusion360` | normal (Proton updating the prefix) — don't Ctrl+C |
| White flashes in the 3D view | DirectX 11 in use — the launcher forces OpenGL; check you didn't start with `FUSION_OPENGL=0` |
| Boxes over other apps / Firefox | open issue — see `TODO.md` (kill test, Z-window Proton) |
| Black 3D view | switch OpenGL ↔ DirectX 11 |
| Slow, not in `nvidia-smi` | running on Intel — check the NVIDIA block in `bin/fusion360` |
| Generic icon | install Fusion first, then `./install.sh` again |
| Pasted command with `# comment` fails (zsh) | add `setopt interactivecomments` to `~/.zshrc` |

## Testing a fix safely

Experiment on a copy of the prefix, never the real one:

```bash
mkdir -p ~/umu-test
cp -a "$(cat ~/.config/fusion360-proton/prefix)" ~/umu-test/fusion-copy
PROTON_VERSION=<other-proton> FUSION_PREFIX=~/umu-test/fusion-copy fusion360
```

Same routine every time: new design → sketch + extrude → orbit/move for a minute →
switch to Firefox and back. Note freezes, white flashes, boxes.
Don't sign in from the copy — the browser hands the link to the real prefix.

## Docs

```bash
sudo dnf install mdbook
mdbook serve docs --open
```

## Fix log

Newest first.

**2026-12-03 — White flashes.** Not the GPU (same on Intel via `FUSION_GPU=intel`), not the
navigation bar. `PROTON_LOG=1` showed DXVK shared-texture failures in DirectX 11 mode
(`Failed to open shared NT handle`, `Failed to create keyed mutex`). Switching to OpenGL stopped them.

**2026-12-03 — Icon.** Fusion360.ico from the Start-menu shortcut; `icotool` chokes on it, so `install.sh` copies the PNG out with Python.

**2026-12-02 — Working setup.** Signed in and running. Found on the way:
- Fusion installs to `users/steamuser/AppData/Local/...`, not `Program Files` → scripts search `drive_c`.
- Sign-in error box when signing in from the Steam install session → sign in via `fusion360`.
- GE-Proton not listed until Steam was restarted.
- `PROTON_ENABLE_WAYLAND=1` → black 3D view.

**2026-12-01 — libheif i686 conflict.** `dnf install steam` failed with Updates repo off →
install with `--enable-repo=updates`.

Versions: Fedora 44 GNOME Wayland · NVIDIA 620.73.04, RTX 4060 Laptop · GE-Proton10-32
