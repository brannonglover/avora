#!/bin/bash
# Regenerates website/scripts/dmg/DS_Store, the Finder layout of the window the
# DMG opens in: its size, the icon size, and where Avora and the Applications
# shortcut sit. package-dmg.sh copies it into every DMG as .DS_Store.
#
#   bash website/scripts/dmg-layout.sh
#
# Finder only writes that file itself, so this mounts a stand-in volume with the
# same two names, has Finder arrange it, and keeps what Finder wrote. Run it from
# a logged-in session; macOS asks once to let the terminal control Finder, and a
# Finder window opens and closes while it runs.
set -euo pipefail

SITE_DIR="$(cd "$(dirname "$0")/.." && pwd)"
DEST="$SITE_DIR/scripts/dmg/DS_Store"
VOLNAME="Avora Layout"

# Window bounds are {left, top, right, bottom} in screen points, title bar
# included. Positions are icon centres inside the window.
WINDOW_WIDTH=520
WINDOW_HEIGHT=320
ICON_SIZE=128
APP_X=140
APPLICATIONS_X=380
ICON_Y=130

STAGE="$(mktemp -d "${TMPDIR:-/tmp}/avora-dmg-layout.XXXXXX")"
MOUNT="/Volumes/$VOLNAME"
cleanup() {
  hdiutil detach -quiet "$MOUNT" 2> /dev/null || true
  rm -rf "$STAGE"
}
trap cleanup EXIT

[[ ! -e "$MOUNT" ]] || { echo "$MOUNT is already mounted. Eject it first." >&2; exit 1; }

mkdir -p "$STAGE/root/Avora.app"
ln -s /Applications "$STAGE/root/Applications"
hdiutil create -quiet -volname "$VOLNAME" -srcfolder "$STAGE/root" \
  -fs APFS -format UDRW -size 20m -ov "$STAGE/layout.dmg"
hdiutil attach -quiet -noautoopen "$STAGE/layout.dmg"

osascript <<EOF
tell application "Finder"
  tell disk "$VOLNAME"
    open
    set current view of container window to icon view
    set toolbar visible of container window to false
    set statusbar visible of container window to false
    set the bounds of container window to {200, 120, $((200 + WINDOW_WIDTH)), $((120 + WINDOW_HEIGHT))}
    set viewOptions to the icon view options of container window
    set arrangement of viewOptions to not arranged
    set icon size of viewOptions to $ICON_SIZE
    set text size of viewOptions to 13
    set position of item "Avora.app" of container window to {$APP_X, $ICON_Y}
    set position of item "Applications" of container window to {$APPLICATIONS_X, $ICON_Y}
    close
    open
    update without registering applications
    delay 2
    close
  end tell
end tell
EOF

# Finder writes .DS_Store a moment after the window closes.
for _ in {1..20}; do
  [[ -s "$MOUNT/.DS_Store" ]] && break
  sleep 0.5
done
[[ -s "$MOUNT/.DS_Store" ]] || { echo "Finder didn't write $MOUNT/.DS_Store." >&2; exit 1; }

mkdir -p "$(dirname "$DEST")"
cp "$MOUNT/.DS_Store" "$DEST"
echo "Wrote $DEST"
