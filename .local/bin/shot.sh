#!/bin/sh
# usage: shot full | region
tmp=$(mktemp /tmp/shot-XXXXXX.png) || exit 1
trap 'rm -f "$tmp"' EXIT

case "$1" in
region) maim -s -u "$tmp" ;;
*) maim -u "$tmp" ;;
esac || exit 0 # Esc during selection = cancel

# copy to clipboard immediately
xclip -selection clipboard -t image/png -i "$tmp"

# preview window; q/Esc closes it, "1" saves a copy
feh --class ScreenshotPreview --title "Screenshot" -g 900x600 --scale-down \
    --action1 ';mkdir -p ~/Pictures/Screenshots && cp %F ~/Pictures/Screenshots/shot-$(date +%F_%H-%M-%S).png' \
    "$tmp"
