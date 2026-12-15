#!/usr/bin/env bash
set -euo pipefail
# Run at patched root with two independently built SNES directories.
D=$(cd "$(dirname "$0")" && pwd)
T=$(mktemp -d)
python3 "$D/test.py" "$1" "$2" "$T/run"
cmp "$T/run/coverage.json" "$D/coverage.json"
cmp "$T/run/i1_manifest.candidate.h" "$D/i1_manifest.candidate.h"
python3 "$D/audit.py" . "$D/coverage.json"
