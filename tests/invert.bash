#!/usr/bin/env bash
set -euo pipefail

invert=${1:-./invert}

check() {
    printf '%b' "$1" | "$invert" /dev/stdin /dev/stdout | cmp - <(printf '%b' "$2")
}

reject() {
    local status=0
    printf '%b' "$1" | "$invert" /dev/stdin /dev/null 2>/dev/null || status=$?
    if [[ $status != "$2" ]]; then
        echo "Malformed image returned status $status instead of $2: $1" >&2
        exit 1
    fi
}

check 'P2\n# comment\n3 1\n15\n0 7 15\n' 'P2\n3 1\n15\n15 8 0\n'
# The first raw sample can be whitespace or a comment marker.
check 'P5\n3 1\n255\n\x0a\x00\xff' 'P5\n3 1\n255\n\xf5\xff\x00'
check 'P6\n1 # width\n1\n255\n\x23\x7f\xff' 'P6\n1 1\n255\n\xdc\x80\x00'
check 'P5\n1 1\n1023\n\x01\x23' 'P5\n1 1\n1023\n\x02\xdc'
check 'P6\n1 1\n65535\n\xff\xff\x12\x34\x00\x00' 'P6\n1 1\n65535\n\x00\x00\xed\xcb\xff\xff'

reject 'P6\n1 1\n255\n\x10\x20' 4
reject 'P5\n1 1\n256\n\x01' 4
reject 'P5\n1 1\n10\n\x0b' 4
reject 'P2\n1 1\n0\n0\n' 3
reject 'P2\n1 1\n255\n-1\n' 4
