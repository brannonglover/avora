#!/bin/sh
# Renders the Facebook images to PNGs. Name the ones to render, or none for all:
#   marketing/facebook/render.sh iphone
# Set OUT to write somewhere else, to compare before replacing what's here.
set -e
cd "$(dirname "$0")"
OUT="${OUT:-.}"

render() { # page out width height
  mkdir -p "$(dirname "$OUT/$2")"
  swift render.swift "$1" "$OUT/$2" "$3" "$4"
}

[ $# -gt 0 ] || set -- profile cover ads intro iphone
for name; do
  case "$name" in
    profile) render profile.html profile.png 1080 1080 ;;
    cover) render cover.html cover.png 1640 624 ;;
    ads)
      n=1
      for v in tabs spaces preview arc intelligence; do
        render "ads.html#$v" "ads/ad-$n-$v.png" 1080 1080
        n=$((n + 1))
      done
      ;;
    intro | iphone) render "$name.html" "$name/$name-portrait.png" 1080 1350 ;;
    *) echo "Unknown image: $name" >&2; exit 1 ;;
  esac
done
