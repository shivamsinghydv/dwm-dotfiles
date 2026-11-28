#!/usr/bin/env bash
# screenshot.sh - macOS-style screenshots for dwm
#   tap key  -> full screen
#   hold key -> region select
# The capture is copied to the clipboard and shown in a preview window.
# Nothing is saved unless you press "1" in the preview (q/Esc closes it).
#
# usage: screenshot.sh press|release|full|region|save <file>|init|setup

set -u

KEYSYM="XF86LaunchA" # F3 on the MacBook Air
HOLD=0.35            # seconds before a press counts as a hold
SAVE_DIR="$HOME/Pictures/Screenshots"
PREVIEW_CLASS="ScreenshotPreview"

SELF=$(readlink -f "$0")
RUNDIR="${XDG_RUNTIME_DIR:-/tmp}"
STATE="$RUNDIR/screenshot-key.state"
LOCK="$RUNDIR/screenshot.lock"
TMP=""

msg() { # msg <title> [body]  - desktop notification if available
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
now_ms() { date +%s%3N; }
keycode() {
    xmodmap -pke 2>/dev/null | awk -v k="$KEYSYM" '
        { for (i = 4; i <= NF; i++) if ($i == k) { print $2; exit } }'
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

press() {
    local tok age prev
    if [ -e "$STATE" ]; then
        prev=$(cat "$STATE" 2>/dev/null || echo 0)
        age=$(($(now_ms) - ${prev:-0}))
        [ "$age" -lt 3000 ] && exit 0 # key repeat; ignore stale state only
    fi
    tok=$(now_ms)
    echo "$tok" >"$STATE" || die "cannot write $STATE"
    (
        sleep "$HOLD"
        if [ "$(cat "$STATE" 2>/dev/null)" = "$tok" ]; then # still held
            rm -f "$STATE"
            exec "$SELF" region
        fi
    ) >/dev/null 2>&1 &
}

release() {
    [ -e "$STATE" ] || exit 0 # hold already triggered a region
    rm -f "$STATE"
    setsid -f "$SELF" full >/dev/null 2>&1
}

init() { # run from ~/.xinitrc: disable autorepeat on the key, start sxhkd
    local code
    need xset xmodmap sxhkd setsid
    code=$(keycode)
    [ -n "$code" ] || die "no keycode found for $KEYSYM (check with: xev)"
    xset -r "$code" || die "xset -r $code failed"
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
    if [ -f "$rc" ] && grep -q "$SELF" "$rc"; then
        echo "sxhkd bindings already present in $rc"
    else
        printf '\n%s\n    %s press\n\n@%s\n    %s release\n' \
            "$KEYSYM" "$SELF" "$KEYSYM" "$SELF" >>"$rc" ||
            die "cannot write $rc"
        echo "Wrote bindings to $rc"
    fi
    echo "Add this to ~/.xinitrc before 'exec dwm':  $SELF init &"
}

case "${1:-}" in
press) press ;;
release) release ;;
full | region) capture "$1" ;;
save) save "${2:-}" ;;
init) init ;;
setup) setup ;;
*)
    echo "usage: ${0##*/} press|release|full|region|save <file>|init|setup" >&2
    exit 2
    ;;
esac
