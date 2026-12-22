#!/bin/sh
# weaken.sh OBJECT NM OBJCOPY
# Make every definition in OBJECT weak, so a C body still in the port wins over
# the C++ one. Undefined symbols stay strong: a missing function must remain a
# link error, not become a null pointer (plain --weaken weakens those too).
set -e
"$2" -g --defined-only "$1" | awk 'NF == 3 { print $3 }' > "$1.defs"
"$3" --weaken-symbols="$1.defs" "$1"
