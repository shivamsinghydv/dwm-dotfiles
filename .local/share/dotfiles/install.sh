#!/usr/bin/env bash
# Restore helper. Run after `dot checkout -f`. Safe to re-run.
set -uo pipefail
META="$HOME/.local/share/dotfiles"
step() { printf '\n==> %s\n' "$*"; }

step "apt packages"
CORE="xorg xinit x11-xserver-utils x11-xkb-utils build-essential pkg-config git gh curl zsh vim
picom autocutsel clipit lxpolkit sxhkd rofi suckless-tools feh libnotify-bin xss-lock maim xclip
ffmpeg pulseaudio-utils network-manager starship mpd mpc ncmpcpp mpv pipewire pipewire-pulse
wireplumber pavucontrol thunar btop htop fonts-font-awesome pipx python3-pip
libx11-dev libxft-dev libxinerama-dev libfontconfig1-dev libfreetype-dev libimlib2-dev
libxcb1-dev libx11-xcb-dev libxcb-res0-dev libxext-dev libxrandr-dev libcrypt-dev"
sudo apt-get update
AVAIL=()
for p in $CORE; do
  if apt-cache show "$p" >/dev/null 2>&1; then AVAIL+=("$p"); else echo "not in apt: $p"; fi
done
sudo apt-get install -y "${AVAIL[@]}"
echo "(everything that was manually installed on the old machine: $META/packages.txt)"

step "chadwm"
( cd "$HOME/chadwm/chadwm" && make clean && make && sudo install -Dm755 dwm /usr/local/bin/chadwm ) \
  || echo "chadwm build FAILED"

step "st"
( cd "$HOME/.local/src/st" && make && sudo make install ) || echo "st build FAILED"

step "chadlock (lock screen helper)"
( cd "$HOME/chadwm/chadwm-extras" && make && install -Dm755 lock "$HOME/.local/bin/chadlock" ) \
  || echo "chadlock build FAILED; see chadwm-extras/README.txt"

step "deno"
[ -x "$HOME/.deno/bin/deno" ] || curl -fsSL https://deno.land/install.sh | sh -s -- --no-modify-path

step "nvm"
[ -d "$HOME/.nvm" ] || curl -fsSo- https://raw.githubusercontent.com/nvm-sh/nvm/v0.40.3/install.sh | bash

step "yt-dlp (with the JS challenge solver)"
pipx install "yt-dlp[default]" || pipx upgrade yt-dlp

step "oh-my-zsh (keeps the restored .zshrc)"
[ -d "$HOME/.oh-my-zsh" ] || RUNZSH=no CHSH=no KEEP_ZSHRC=yes \
  sh -c "$(curl -fsSL https://raw.githubusercontent.com/ohmyzsh/ohmyzsh/master/tools/install.sh)"

step "fonts"
fc-cache -f >/dev/null 2>&1 || true

step "user services"
systemctl --user enable --now mpd 2>/dev/null || systemctl --user enable mpd 2>/dev/null || true

step "crontab (wallpaper rotation)"
if [ -s "$META/crontab.txt" ]; then
  ( crontab -l 2>/dev/null | grep -vxFf "$META/crontab.txt"; cat "$META/crontab.txt" ) | crontab -
fi

step "system files (/etc/X11/xorg.conf.d)"
if [ -d "$META/system/xorg.conf.d" ]; then
  sudo mkdir -p /etc/X11/xorg.conf.d
  sudo cp -n "$META"/system/xorg.conf.d/* /etc/X11/xorg.conf.d/
fi

step "login shell"
chsh -s "$(command -v zsh)" || true

cat <<'NOTES'

Still manual:
  - gh auth login, and add an SSH key to GitHub
  - Neovim (the old machine ran a source build; LazyVim needs a recent version)
  - pandoc, tectonic, agy: see nonapt.txt for versions
  - wakatime: reinstall and add your API key
  - hardware drivers built from source (8821au WiFi, facetimehd camera): see upstreams.txt
  - wallpapers: restored only if they were small enough to be in the repo
Then log out, log in on tty1 (startx runs from ~/.zprofile).
NOTES
