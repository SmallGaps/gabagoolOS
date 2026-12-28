#!/bin/sh
# Run on the host. Use SANITIZERS=thread to check the producer/reader race.
set -eu
here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
work=$(mktemp -d "${TMPDIR:-/tmp}/sloppy-trail.XXXXXX")
trap 'rm -rf "$work"' EXIT HUP INT TERM

# Compile the real queue, leaving Linux device IO out of the host test.
awk '/^#define TOUCH_TRAIL / {copy=1}
     /^int button_touch_trail\(/ {last=1}
     copy {print}
     last && /^}/ {exit}' "$here/../../../firmware/target/hosted/button-devinput.c" > "$work/trail.inc"

"${CC:-cc}" -std=c11 -O1 -g -Wall -pthread ${SANITIZERS:+-fsanitize="$SANITIZERS"} \
    -I"$work" "$here/touch_trail_test.c" -o "$work/test"
UBSAN_OPTIONS="${UBSAN_OPTIONS:+$UBSAN_OPTIONS:}halt_on_error=1" "$work/test"
