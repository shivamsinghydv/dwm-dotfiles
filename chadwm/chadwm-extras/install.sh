#!/bin/bash
# install.sh - ONLY run this when you're happy with what try.sh showed you.
# Builds the locker and copies the scripts into ~/.local/bin. Does not touch config.h or .xinitrc.
set -e
here="$(cd "$(dirname "$0")" && pwd)"; cd "$here"
make
mkdir -p "$HOME/.local/bin"
if [ -f "$HOME/.local/bin/powermenu" ] && [ ! -f "$HOME/.local/bin/powermenu.old" ]; then
    cp "$HOME/.local/bin/powermenu" "$HOME/.local/bin/powermenu.old"
    echo "backed up your old powermenu -> ~/.local/bin/powermenu.old"
fi
install -m755 powermenu lockscreen autolock "$HOME/.local/bin/"
install -m755 lock "$HOME/.local/bin/chadlock"
echo "installed: powermenu lockscreen autolock chadlock  ->  ~/.local/bin"
echo "next: see README.txt (bar icon edit in config.h + autostart line)"
