#!/bin/bash

WALLPAPER_DIR="$HOME/Pictures/walls"
STATE_FILE="$HOME/.cache/current_wallpaper"

if [ ! -d "$WALLPAPER_DIR" ]; then
    exit 1
fi

# Get all wallpapers, exclude the current one to prevent immediate repeats, then shuffle
CURRENT_WALL=$(cat "$STATE_FILE" 2>/dev/null)
WALLPAPER=$(find "$WALLPAPER_DIR" -type f \( -name "*.jpg" -o -name "*.png" -o -name "*.webp" -o -name "*.jpeg" \) | grep -vF "$CURRENT_WALL" | shuf -n 1)

# Fallback in case something goes wrong or folder has only 1 image
if [ -z "$WALLPAPER" ]; then
    WALLPAPER=$(find "$WALLPAPER_DIR" -type f \( -name "*.jpg" -o -name "*.png" -o -name "*.webp" -o -name "*.jpeg" \) | shuf -n 1)
fi

if [ -n "$WALLPAPER" ]; then
    export DISPLAY=:0
    export XAUTHORITY="$HOME/.Xauthority"

    feh --bg-fill "$WALLPAPER"

    # Save the newly chosen wallpaper path for next time
    mkdir -p "$(dirname "$STATE_FILE")"
    echo "$WALLPAPER" >"$STATE_FILE"
fi
