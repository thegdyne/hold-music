#!/usr/bin/env bash
#
# Tests Hold Music on this Mac by itself. Start it once and leave it: whenever hold-music-next has a new commit, it builds
# it, runs the unit tests, installs it, plays the play tests, and pushes what happened to the branch test-results, where
# Claude reads it. No Logic, nothing on GitHub's machines. Ctrl-C stops it.
#
# Usage: scripts/auto-test.sh           keeps going
#        scripts/auto-test.sh --once    one round
#
# It works in folders of its own (~/src/hold-music-auto, ~/src/open-starter-auto), so nothing you have checked out moves.
# scripts/prove.txt: a commit with the new tests but not the fixes, then the tests that must fail on it, one a line.

set -uo pipefail

branch=hold-music-next
work="$HOME/src/hold-music-auto"
host="$HOME/src/open-starter-auto"
log="$work.log"

say() { printf '==> %s\n' "$*" | tee -a "$log"; }

folder() {   # its repo, the folder, what to check out there
    [ -d "$2" ] || git -C "$1" worktree add --detach "$2" "$3" >>"$log" 2>&1 || return 1
    git -C "$2" checkout --force --detach "$3" >>"$log" 2>&1 && git -C "$2" submodule update --init --recursive >>"$log" 2>&1
}

unit_tests() {
    (cd "$work" && cmake -S . -B Builds/local -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build Builds/local --target Tests) >>"$log" 2>&1
}

prove() {   # the new tests fail without the fixes
    local list="$work/scripts/prove.txt" commit name names=() good=0 comma='\,'
    [ -f "$list" ] || return 0
    [ "$(cat "$work.proved" 2>/dev/null)" != "$(cat "$list")" ] || return 0
    commit=$(head -n 1 "$list")
    while IFS= read -r name; do [ -z "$name" ] || names+=("$name"); done < <(tail -n +2 "$list")
    cp "$list" "$work.list"
    say "Checking that the ${#names[@]} new tests fail without the fixes ($commit)"
    folder "$home" "$work" "$commit" && unit_tests || { say "PROVE: couldn't build $commit"; return 0; }
    for name in "${names[@]}"; do
        "$work/Builds/local/Tests" "${name//,/$comma}" >"$work.one" 2>&1   # a comma would be two names to Catch2
        cat "$work.one" >>"$log"
        if grep -q "test cases*:.*failed" "$work.one"; then good=$((good + 1))
        else say "PROVE: doesn't fail without the fix, so it proves nothing: $name"; fi
    done
    say "PROVE: $good of ${#names[@]} fail without the fixes, as they should"
    [ "$good" != "${#names[@]}" ] || cp "$work.list" "$work.proved"
}

round() {   # the commit
    folder "$home" "$work" "$1" || { say "FAILED: couldn't check out $1"; return 1; }
    prove
    folder "$home" "$work" "$1" || { say "FAILED: couldn't check out $1"; return 1; }
    say "Building the unit tests"
    unit_tests || { say "FAILED: it doesn't build"; return 1; }
    say "Unit tests"
    (cd "$work" && Builds/local/Tests) 2>&1 | tee -a "$log" | tail -n 3
    [ "${PIPESTATUS[0]}" = 0 ] || { say "FAILED: unit tests"; return 1; }
    while pgrep -xq "Logic Pro"; do say "Logic is open: waiting for it to be quit before installing"; sleep 60; done
    say "Building and installing the plugin"
    (cd "$work" && scripts/build-local.sh) >>"$log" 2>&1 || { say "FAILED: the plugin's build or auval"; return 1; }
    rm -rf "$HOME/Library/Caches/AudioUnitCache"
    say "Play tests"
    folder "$HOME/src/open-starter" "$host" origin/starter-play-tests-clicks || { say "FAILED: no test host"; return 1; }
    "$host/scripts/test-plugin.sh" "$work" 2>&1 | tee -a "$log" | grep -E "^FAIL|^ +[a-z]+\.txt:|passed|Send this"
    [ "${PIPESTATUS[0]}" = 0 ] || { say "FAILED: play tests"; return 1; }
    say "ALL PASSED: $(git -C "$work" log -1 --format='%h %s')"
}

publish() {   # the commit: its log goes to test-results as latest.txt, without touching any folder
    local blob tree commit parent
    git -C "$home" fetch -q origin "+refs/heads/test-results:refs/remotes/origin/test-results" 2>/dev/null
    parent=$(git -C "$home" rev-parse -q --verify refs/remotes/origin/test-results)
    blob=$(tail -c 400000 "$log" | git -C "$home" hash-object -w --stdin) || return 1
    tree=$(printf '100644 blob %s\tlatest.txt\n' "$blob" | git -C "$home" mktree) || return 1
    commit=$(git -C "$home" commit-tree "$tree" ${parent:+-p "$parent"} -m "$(grep -E '^==> (ALL PASSED|FAILED)' "$log" | tail -n 1 | cut -c5- | cut -c1-80) [skip ci]") || return 1
    git -C "$home" push -q origin "$commit:refs/heads/test-results"
}

main() {
    [ "$(uname -s)" = "Darwin" ] || [ -n "${AUTO_TEST_ANYWHERE:-}" ] || { echo "error: this script only runs on macOS" >&2; exit 1; }
    PATH="$PATH:/opt/local/bin:/opt/homebrew/bin:/usr/local/bin"
    home="$(cd "$(dirname "$0")/.." && pwd)"
    local now last="" once="${1:-}"
    echo "Watching $branch. Leave this open. Ctrl-C stops it."
    while true; do
        git -C "$home" fetch -q origin 2>/dev/null
        git -C "$HOME/src/open-starter" fetch -q origin 2>/dev/null
        now=$(git -C "$home" rev-parse --short=7 "origin/$branch")
        if [ -n "$now" ] && [ "$now" != "$last" ]; then
            last="$now"
            : > "$log"
            say "$now, $(date '+%d %b %H:%M')"
            round "$now"
            if publish; then echo "==> Sent to Claude. Waiting for the next one."
            else echo "==> Couldn't push the result. It is in $log: send that."; fi
        fi
        [ "$once" != "--once" ] || return 0
        sleep 20
    done
}

main "$@"
