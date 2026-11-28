chadwm extras: power-icon menu, themed lock screen, auto-lock
=============================================================

TRY FIRST (changes nothing on your system)
  sudo apt install build-essential libx11-dev libxft-dev libimlib2-dev libxinerama-dev libpam0g-dev rofi xss-lock
  chmod +x try.sh install.sh
  ./try.sh build       compile the lock screen
  ./try.sh menu        2x2 power menu, dry run (prints what it WOULD do)
  ./try.sh lock        lock screen preview in a window  (password: demo, Esc quits)
  ./try.sh reallock    real lock for a moment (your login password)
  ./try.sh autolock    locks after 20 s idle;  ./autolock --stop  to end the test

Your wallpaper: write its path into ~/.cache/current-wallpaper from wallpaper-switch.sh
  (e.g.  echo "$img" > ~/.cache/current-wallpaper ), or export LOCK_WALLPAPER=/path/img.png.
  feh users: ~/.fehbg is read automatically.

INSTALL WHEN HAPPY
  ./install.sh
  1) bar icon: in config.h replace the launcher block with
         static const char *powercmd[] = { "sh", "-c", "$HOME/.local/bin/powermenu", NULL };
         static const Launcher launchers[] = {
             { powercmd, "\xef\x80\x91" },      /* power icon (Nerd Font f011) */
         };
     then rebuild chadwm (./apply_chadwm.sh) and log in again.
     The icon sits at the far LEFT of the bar: chadwm only supports clickable
     buttons there, the status text on the right is one click zone.
  2) auto-lock: add this line to ~/.xinitrc-chadwm before 'exec chadwm':
         ~/.local/bin/autolock &
     (10 minutes; change with: autolock --minutes 15)
  3) Mod+Shift+e already runs ~/.local/bin/powermenu, so it now opens the new menu.
     Remove that line from config.h if you only want the icon.

SAFETY
  - The locker refuses to start if PAM can't verify passwords (so it can't lock you out).
  - If it's killed or crashes, lockscreen restarts it immediately.
  - Emergency exit: Ctrl+Alt+F2, log in, run:  pkill -x chadlock; pkill -x lock
  - It's a small hobby locker, not audited like slock/i3lock: fine for a desk, not a threat model.
