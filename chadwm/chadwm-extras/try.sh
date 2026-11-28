#!/bin/bash
# try.sh - test everything WITHOUT changing your chadwm setup.
#   ./try.sh build        compile the lock screen
#   ./try.sh menu         power menu (dry run: prints what it would do, shuts nothing down)
#   ./try.sh lock         lock screen preview in a window (password: demo, Esc quits)
#   ./try.sh reallock     REAL lock for a moment (use your login password)
#   ./try.sh autolock     lock after 20 s idle - then  ./autolock --stop  when you're done
here="$(cd "$(dirname "$0")" && pwd)"
cd "$here" || exit 1
chmod +x powermenu lockscreen autolock 2>/dev/null
need_build() { [ -x ./lock ] || make; }
case "${1:-}" in
    build)     make ;;
    menu)      ./powermenu --dry-run ;;
    lock)      need_build && ./lockscreen --demo ;;
    reallock)
        need_build || exit 1
        echo "Real lock in 3 s. Escape hatch if something goes wrong: Ctrl+Alt+F2, log in, run:  pkill -x lock; pkill -x chadlock"
        sleep 3; ./lockscreen ;;
    autolock)  need_build && ./autolock --seconds 20 && echo "Don't touch keyboard/mouse for 20 s.   Stop with: $here/autolock --stop" ;;
    *) sed -n '2,8p' "$0" | sed 's/^# \{0,1\}//' ;;
esac
