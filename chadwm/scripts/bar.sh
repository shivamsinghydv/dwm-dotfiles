#!/bin/dash

# ^c$var^ = fg color
# ^b$var^ = bg color

interval=0

# load colors
. ~/.config/chadwm/scripts/bar_themes/tokyonight

cpu() {
    cpu_val=$(grep -o "^[^ ]*" /proc/loadavg)

    printf "^c$black^ ^b$green^ CPU"
    printf "^c$white^ ^b$grey^ $cpu_val ^b$black^"
}

pkg_updates() {
    updates=$(apt list --upgradable 2>/dev/null | grep -c 'upgradable from')

    if [ "$updates" -eq 0 ]; then
        printf "  ^c$green^    Fully Updated"
    else
        printf "  ^c$white^    $updates updates"
    fi
}

battery() {
    bat=$(ls -d /sys/class/power_supply/BAT* 2>/dev/null | head -1)
    [ -n "$bat" ] || return
    val="$(cat "$bat/capacity")"
    case "$(cat "$bat/status")" in
    Charging) bg=$blue ;;               # charging
    Full | "Not charging") bg=$green ;; # full / plugged in at the charge limit
    *) bg=$red ;;                       # discharging
    esac
    printf "^c$black^ ^b$bg^ BAT"
    printf "^c$white^ ^b$grey^ $val ^b$black^"
}

#battery() {
#    val="$(cat /sys/class/power_supply/BAT0/capacity)"
#    printf "^c$black^ ^b$red^ BAT"
#    printf "^c$white^ ^b$grey^ $val ^b$black^"
#
#}

brightness() {
    printf "^c$red^   "
    printf "^c$red^%.0f\n" $(cat /sys/class/backlight/*/brightness)
}

mem() {
    printf "^c$red^^b$black^  "
    printf "^c$red^ $(free -h | awk '/^Mem/ { print $3 }' | sed s/i//g)"
}

wlan() {
    case "$(cat /sys/class/net/wl*/operstate 2>/dev/null)" in
    up) printf "^c$black^ ^b$blue^ 󰤨 ^d^%s" " ^c$blue^Connected" ;;
    down) printf "^c$black^ ^b$blue^ 󰤭 ^d^%s" " ^c$blue^Disconnected" ;;
    esac
}

clock() {
    printf "^c$black^ ^b$darkblue^ 󱑆 "
    printf "^c$black^^b$blue^ $(date '+%H:%M')  "
}

while true; do

    [ $interval = 0 ] || [ $(($interval % 3600)) = 0 ] && updates=$(pkg_updates)
    interval=$((interval + 1))

    sleep 1 && xsetroot -name "$updates $(cpu) $(battery) $(mem) $(wlan) $(clock)"
done
