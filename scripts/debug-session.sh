#!/usr/bin/env bash
#
# Records a play test of a Hold Music debug build (branch hold-music-v43-debug): its log, and a screenshot each time
# something happens, each named for its line in the log. Ctrl-C ends it and puts one zip on the Desktop.
#
# Usage: scripts/debug-session.sh      then play in Logic, with the Hold Music window open
#
# macOS asks once to let the terminal record the screen: System Settings, Privacy & Security, Screen & System Audio
# Recording. Everything on the screens is in the pictures.

set -uo pipefail

log="$HOME/Desktop/hold-music-debug.csv"
name="hold-music-session-$(date +%Y%m%d-%H%M%S)"
work="$(mktemp -d)/$name"
every=15   # seconds between pictures when nothing happens
mkdir -p "$work/shots"

if ! screencapture -x -t jpg "$work/test.jpg" 2>/dev/null || [ ! -s "$work/test.jpg" ]; then
    echo "error: can't take a screenshot. Allow the terminal in System Settings, Privacy & Security, Screen & System Audio Recording, then reopen it." >&2
    exit 1
fi
rm -f "$work/test.jpg"

: > "$log"
echo "log_line,time_s,song_beat,what,picture" > "$work/events.csv"

shoot() {   # its name; one picture for each screen
    local to="$work/shots/$1"
    screencapture -x -t jpg "$to.jpg" "$to-screen2.jpg" 2>/dev/null
    local f
    for f in "$to.jpg" "$to-screen2.jpg"; do
        [ -f "$f" ] && sips -Z 1700 -s formatOptions 55 "$f" >/dev/null 2>&1
    done
    return 0
}

finish() {
    trap - INT TERM
    echo
    echo "Finishing..."
    wait
    mv "$log" "$work/hold-music-debug.csv"
    (cd "$(dirname "$work")" && zip -qr "$HOME/Desktop/$name.zip" "$name")
    echo "$(($(wc -l < "$work/events.csv") - 1)) moments, $(ls "$work/shots" | wc -l | tr -d ' ') pictures, $(du -h "$HOME/Desktop/$name.zip" | cut -f1)"
    echo "Send this: $HOME/Desktop/$name.zip"
    exit 0
}
trap finish INT TERM

echo "Recording. Play in Logic with the Hold Music window open. Hold End twice marks something wrong. Ctrl-C here to finish."
was="" last=0 seen=0
while true; do
    sleep 0.25
    # Of the last whole line: its number, time and beat, then what counts as something happening, as name=value.
    now=$(tail -n 2 "$log" 2>/dev/null | cat <(head -n 1 "$log" 2>/dev/null) - | awk -F, '
        NR == 1 { n = NF; for (i = 1; i <= NF; i++) at[$i] = i; next }
        NF == n && $1 != "tick" { line = $0 }
        END {
            if (line == "") exit
            split(line, v, ",")
            printf "%s %s %s", v[at["tick"]], v[at["time_s"]], v[at["song_beat"]]
            m = split("rec play rev rtz slices sync hold_end following waiting_hit to_bar frozen marked starts stops loop_beats", k, " ")
            for (i = 1; i <= m; i++) printf " %s=%s", k[i], v[at[k[i]]]
        }')
    [ -n "$now" ] || continue
    read -r tick time beat state <<< "$now"
    [ "$seen" = 1 ] || { seen=1; echo "Hold Music found."; }
    what=""
    for part in $state; do
        case " $was " in *" $part "*) ;; *) what="$what $part" ;; esac
    done
    clock=$(date +%s)
    if [ -z "$what" ]; then
        [ $((clock - last)) -ge "$every" ] || continue
        what=" nothing"
    fi
    was="$state" last=$clock
    picture=$(printf 'line%06d' "$tick")
    echo "$tick,$time,$beat,${what# },$picture.jpg" >> "$work/events.csv"
    (sleep 0.3; shoot "$picture") &   # once the screen shows it
done
