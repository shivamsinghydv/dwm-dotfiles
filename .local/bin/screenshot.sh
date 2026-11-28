#!/usr/bin/env bash
# screenshot.sh - screenshots for dwm, bound to two separate keys
#   F3 -> full screen
#   F4 -> region select
# The capture is copied to the clipboard and shown in a preview window.
# Nothing is saved unless you press "1" in the preview (q/Esc closes it).
#
# usage:
#   screenshot.sh --test      try the keybinds in a throwaway sxhkd session
#                             (touches no config; Ctrl-C to quit and undo)
#   screenshot.sh setup       write the permanent sxhkd bindings
#   screenshot.sh init        run from ~/.xinitrc (disable autorepeat, start sxhkd)
#   screenshot.sh full|region|save <file>   (used internally by the bindings)
#
# Override keys without editing the file, e.g.:
#   KEY_FULL=F3 KEY_REGION=F4 screenshot.sh --test

set -u

KEY_FULL="${KEY_FULL:-XF86LaunchA}"     # F3 on the MacBook Air
KEY_REGION="${KEY_REGION:-XF86LaunchB}" # F4 on the MacBook Air
SAVE_DIR="$HOME/Pictures/Screenshots"
PREVIEW_CLASS="ScreenshotPreview"

SELF=$(readlink -f "$0")
RUNDIR="${XDG_RUNTIME_DIR:-/tmp}"
LOCK="$RUNDIR/screenshot.lock"
TMP=""

msg() { # msg <title> [body]  - desktop notification (+ terminal echo in test mode)
    [ -n "${SCREENSHOT_TEST:-}" ] && echo "[test] $1${2:+: $2}" >&2
    command -v notify-send >/dev/null 2>&1 &&
        timeout 2 notify-send -a screenshot "$1" "${2:-}" 2>/dev/null
    return 0
}
die() {
    echo "screenshot: $*" >&2
    msg "Screenshot failed" "$*"
    exit 1
}
need() {
    local c
    for c in "$@"; do
        command -v "$c" >/dev/null 2>&1 || die "missing dependency: $c"
    done
}
keycode() { # keycode <keysym> -> X keycode, empty if not mapped
    xmodmap -pke 2>/dev/null | awk -v k="$1" '
        { for (i = 4; i <= NF; i++) if ($i == k) { print $2; exit } }'
}

# Disable autorepeat on both keys so holding a key can't fire repeat captures.
repeat_off() {
    local ks code
    for ks in "$KEY_FULL" "$KEY_REGION"; do
        code=$(keycode "$ks")
        [ -n "$code" ] || die "no keycode found for $ks (check with: xev)"
        xset -r "$code" || die "xset -r $code failed"
    done
}
repeat_on() {
    local ks code
    for ks in "$KEY_FULL" "$KEY_REGION"; do
        code=$(keycode "$ks")
        [ -n "$code" ] && xset r "$code" 2>/dev/null
    done
    return 0
}

bindings() { # sxhkd bindings text; $1 = optional command prefix
    local cmd
    cmd="${1:-}$(printf '%q' "$SELF")"
    printf '%s\n    %s full\n\n%s\n    %s region\n' \
        "$KEY_FULL" "$cmd" "$KEY_REGION" "$cmd"
}

capture() { # capture full|region
    local mode=$1 out rc
    need maim xclip feh flock
    [ -n "${DISPLAY:-}" ] || die "DISPLAY is not set"

    TMP=$(mktemp "$RUNDIR/shot-XXXXXX.png") || die "cannot create temp file"
    trap 'rm -f "$TMP"' EXIT

    # one capture at a time; lock is released before the preview opens
    exec 9>"$LOCK" || die "cannot open lock file $LOCK"
    flock -n 9 || exit 0

    if [ "$mode" = region ]; then
        out=$(maim -s -u "$TMP" 2>&1)
        rc=$?
    else
        out=$(maim -u "$TMP" 2>&1)
        rc=$?
    fi
    exec 9>&-

    if [ "$rc" -ne 0 ]; then
        case $out in *ancel*) exit 0 ;; esac # Esc during selection
        die "maim failed: ${out:-exit code $rc}"
    fi
    [ -s "$TMP" ] || die "screenshot came out empty"

    xclip -selection clipboard -t image/png -i "$TMP" ||
        msg "Screenshot" "Could not copy to clipboard"
    msg "Screenshot copied" "$mode capture - press 1 in the preview to save"

    feh --class "$PREVIEW_CLASS" --title "Screenshot" -g 900x600 --scale-down \
        --action1 ";$(printf '%q' "$SELF") save %F" "$TMP" ||
        die "could not open preview window"
}

save() { # save <file> - invoked by pressing 1 in the preview
    local src=${1:-} dest
    [ -f "$src" ] || die "nothing to save"
    mkdir -p "$SAVE_DIR" || die "cannot create $SAVE_DIR"
    dest="$SAVE_DIR/shot-$(date +%F_%H-%M-%S).png"
    cp -- "$src" "$dest" || die "could not save to $dest"
    msg "Screenshot saved" "$dest"
}

test_mode() { # throwaway sxhkd session with the real bindings; nothing is installed
    local rc
    need sxhkd xset xmodmap maim xclip feh flock
    [ -n "${DISPLAY:-}" ] || die "DISPLAY is not set"
    if pgrep -x sxhkd >/dev/null; then
        die "sxhkd is already running and would conflict; stop it first (pkill -x sxhkd), then re-run --test"
    fi

    rc=$(mktemp "$RUNDIR/sxhkd-test-XXXXXX.rc") || die "cannot create temp config"
    # SCREENSHOT_TEST=1 makes the capture commands echo their status here
    bindings "SCREENSHOT_TEST=1 " >"$rc"

    trap 'repeat_on; rm -f "$rc"; echo; echo "Test finished: nothing was changed."' EXIT
    repeat_off

    echo "TEST MODE - temporary bindings active:"
    echo "  $KEY_FULL   -> full screen"
    echo "  $KEY_REGION -> region select"
    echo "Press the keys now. Ctrl-C to quit (autorepeat is restored, nothing is saved)."
    echo "If it works, run:  $SELF setup"
    echo
    sxhkd -c "$rc"
}

init() { # run from ~/.xinitrc: disable autorepeat on the keys, start sxhkd
    need xset xmodmap sxhkd setsid
    repeat_off
    pgrep -x sxhkd >/dev/null || setsid -f sxhkd >/dev/null 2>&1
}

setup() { # one-time: write the sxhkd bindings, report anything missing
    local rc="$HOME/.config/sxhkd/sxhkdrc" c missing=()
    for c in maim xclip feh sxhkd xset xmodmap setsid flock; do
        command -v "$c" >/dev/null 2>&1 || missing+=("$c")
    done
    if [ "${#missing[@]}" -gt 0 ]; then
        echo "Missing: ${missing[*]}"
        echo "Install: sudo apt install maim xclip feh sxhkd x11-xserver-utils x11-xkb-utils util-linux libnotify-bin"
    fi

    mkdir -p "$(dirname "$rc")" || die "cannot create $(dirname "$rc")"
    if [ -f "$rc" ] && grep -qF "$SELF" "$rc"; then
        echo "sxhkd bindings already present in $rc"
    else
        { echo; bindings; } >>"$rc" || die "cannot write $rc"
        echo "Wrote bindings to $rc"
    fi
    echo "Add this to ~/.xinitrc before 'exec dwm':  $SELF init &"
    echo "To apply now without restarting X:  pkill -x sxhkd; $SELF init"
}

# --test may appear anywhere in the arguments
for a in "$@"; do
    [ "$a" = "--test" ] && { test_mode; exit 0; }
done

case "${1:-}" in
full | region) capture "$1" ;;
save) save "${2:-}" ;;
init) init ;;
setup) setup ;;
*)
    echo "usage: ${0##*/} --test | setup | init | full | region | save <file>" >&2
    exit 2
    ;;
esac
