

# >>> lockscreen-login >>>
# boot straight into X on tty1; when X exits the session ends and the lock screen returns
if [ -z "${DISPLAY:-}" ] && [ "$(tty)" = /dev/tty1 ]; then
    exec startx
fi
# <<< lockscreen-login <<<

