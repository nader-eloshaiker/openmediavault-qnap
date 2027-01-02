#!/bin/sh
# Download the <name>-dkms .debs that 0xGiddi's release workflows build,
# as pinned in drivers/<name>/source, and check their SHA-256.
# Usage: drivers/fetch.sh OUTDIR [NAME...]   (default: every driver)
set -eu

here=$(cd "$(dirname "$0")" && pwd)
out=$(mkdir -p "$1" && cd "$1" && pwd)
shift
if [ $# -eq 0 ]; then
    for dir in "$here"/*/; do set -- "$@" "$(basename "$dir")"; done
fi

for name in "$@"; do
    unset REPO TAG DEB SHA256
    # shellcheck source=/dev/null
    . "$here/$name/source"
    if [ -z "${TAG:-}" ] || [ -z "${DEB:-}" ] || [ -z "${SHA256:-}" ]; then
        echo "$name: set TAG, DEB and SHA256 in drivers/$name/source" >&2
        exit 1
    fi
    curl -fsSL --retry 3 -o "$out/$DEB" "$REPO/releases/download/$TAG/$DEB"
    (cd "$out" && echo "$SHA256  $DEB" | sha256sum -c --quiet -) || {
        echo "$name: $DEB does not match SHA256 in drivers/$name/source" >&2
        rm -f "$out/$DEB"
        exit 1
    }
    echo "fetched $DEB ($REPO, $TAG)"
done
