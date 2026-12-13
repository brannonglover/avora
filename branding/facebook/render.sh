#!/bin/sh
# Renders profile.html and cover.html to PNGs with headless Chrome, using a
# throwaway profile so it never touches your real Chrome.
set -e
cd "$(dirname "$0")"
CHROME="/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"
PROFILE="$(mktemp -d)"
trap 'rm -rf "$PROFILE"' EXIT

render() { # html out width height
  "$CHROME" --headless=new --user-data-dir="$PROFILE" --hide-scrollbars \
    --force-device-scale-factor=1 --window-size="$3,$4" \
    --allow-file-access-from-files --virtual-time-budget=5000 \
    --screenshot="$PWD/$2" "file://$PWD/$1" 2>/dev/null
}

render profile.html avora-facebook-profile.png 1080 1080
render cover.html avora-facebook-cover.png 1640 624
echo "Wrote avora-facebook-profile.png and avora-facebook-cover.png"

mkdir -p ads
n=1
for v in tabs spaces preview arc intelligence; do
  render "ad.html?v=$v" "ads/avora-ad-$n-$v.png" 1080 1080
  n=$((n + 1))
done
echo "Wrote ads/avora-ad-1..5"

render post.html avora-facebook-post.png 1080 1350
echo "Wrote avora-facebook-post.png"
