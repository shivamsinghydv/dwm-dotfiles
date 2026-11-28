# Debian + chadwm dotfiles

Bare git repo, work tree = `$HOME`.

## Restore on a new machine
```sh
git clone --bare git@github.com:YOUR_USER/dwm-dotfiles.git ~/.dotfiles
alias dot='git --git-dir=$HOME/.dotfiles --work-tree=$HOME'
dot checkout -f
dot config status.showUntrackedFiles no
bash ~/.local/share/dotfiles/install.sh
```

## Layout
- `~/chadwm` (running WM and bar) and `~/.config/chadwm` (bar.sh sources its theme from here)
- `~/.local/src/st`, `~/.local/bin/*` scripts, `~/.xinitrc`, `~/.zshrc`, `~/.config/*`
- `~/.local/share/dotfiles/`: upstreams.txt (remotes and commits), packages.txt,
  nonapt.txt, crontab.txt, system/, install.sh
