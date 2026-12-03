#!/usr/bin/env bash
# install.sh - copy the launcher and menu entries into your home folder,
# register the sign-in link handlers and add the Fusion icon.
# Safe to run again after every change.
set -e
cd "$(dirname "$0")"

BIN="$HOME/.local/bin"
APPS="$HOME/.local/share/applications"
PREFIX_FILE="$HOME/.config/fusion360-proton/prefix"
mkdir -p "$BIN" "$APPS"

# 1. Scripts
install -m 755 bin/fusion360 bin/fusion360-check "$BIN/"

# 2. Menu entry + link handler (fill in the real path to the launcher)
for f in applications/*.desktop; do
  sed "s#@BIN@#$BIN#" "$f" > "$APPS/$(basename "$f")"
done

# 3. Send adsk:// and adskidmgr:// links to the handler
xdg-mime default fusion360-uri.desktop x-scheme-handler/adsk
xdg-mime default fusion360-uri.desktop x-scheme-handler/adskidmgr
update-desktop-database "$APPS" 2>/dev/null || true

# 4. Icon - the Start-menu shortcut uses .../webdeploy/production/<hash>/Fusion360.ico
#    (only that depth: add-ins have their own Fusion360.ico files deeper down)
if [ ! -f "$PREFIX_FILE" ]; then
  echo "Note: no icon yet - install Fusion first, then run ./install.sh again."
else
  PROD="$(find "$(cat "$PREFIX_FILE")/pfx/drive_c" -type d -path '*/webdeploy/production' -print -quit 2>/dev/null)"
  ICO=""
  if [ -n "$PROD" ]; then
    ICO="$(find "$PROD" -mindepth 2 -maxdepth 2 -name Fusion360.ico -printf '%T@ %p\n' \
             | sort -n | tail -n1 | cut -d' ' -f2-)"
  fi
  TMP="$(mktemp)"
  # Copy the largest PNG image out of the .ico (plain Python; icotool chokes on Fusion's .ico)
  if [ -n "$ICO" ] && SIZE="$(python3 - "$ICO" "$TMP" 2>/dev/null <<'PY'
import struct, sys
data = open(sys.argv[1], "rb").read()
count = struct.unpack("<H", data[4:6])[0]
best = None
for i in range(count):
    entry = data[6 + 16 * i : 22 + 16 * i]
    width = entry[0] or 256                      # 0 means 256 in the ICO format
    size, offset = struct.unpack("<II", entry[8:16])
    image = data[offset : offset + size]
    if image[:4] == b"\x89PNG" and (best is None or width > best[0]):
        best = (width, image)
if best is None:
    sys.exit(1)
open(sys.argv[2], "wb").write(best[1])
print(best[0])
PY
)"; then
    DIR="$HOME/.local/share/icons/hicolor/${SIZE}x${SIZE}/apps"
    mkdir -p "$DIR"
    cp "$TMP" "$DIR/fusion360.png"
    gtk-update-icon-cache -f -t "$HOME/.local/share/icons/hicolor" 2>/dev/null || true
    echo "Icon installed (${SIZE}px) from $ICO"
  else
    echo "Note: no usable Fusion360.ico found - menu entry keeps a generic icon."
  fi
  rm -f "$TMP"
fi

echo "Installed. Run 'fusion360-check' to verify."
