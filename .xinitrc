#!/bin/sh
pkill slstatus 2>/dev/null
setxkbmap -option caps:escape
xset r rate 250 50
picom -b --backend glx --vsync
zsh ~/.local/bin/wallpaper-switch.sh &
autocutsel -fork
autocutsel -selection PRIMARY -fork
~/.local/bin/autolock &
clipit &
lxpolkit &
/home/shivam/.local/bin/screenshot.sh init &
dbus-update-activation-environment --systemd DISPLAY XAUTHORITY
sh ~/chadwm/scripts/bar.sh &
# >>> lockscreen-login >>>
# the lock screen is the login screen: the window manager starts only after you unlock
until "/home/shivam/.local/bin/lockscreen"; do sleep 1; done
# <<< lockscreen-login <<<
exec /usr/local/bin/chadwm
