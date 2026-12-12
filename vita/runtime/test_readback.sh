#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"

trace() {
    awk 'NR > 1 { gsub(/(left|center|right)=/, ""); print "Orbit GPU", NR-2, $5, $6, $7 }' expected.txt
}
trace | awk -f readback.awk expected.txt -
if trace | sed '3d' | awk -f readback.awk expected.txt -; then
    echo "Accepted a missing right-hand pass" >&2
    exit 1
fi
if trace | sed 's/ff30bdff/ff000000/g' | awk -f readback.awk expected.txt -; then
    echo "Accepted a black marker" >&2
    exit 1
fi
