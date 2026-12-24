#!/usr/bin/env bash
# A new worktree that builds: tools/new_worktree.sh PATH BRANCH [START]
#
# BRANCH is made from START (master) unless it exists. What is not in the
# repository comes from the main checkout: links to the files in bin/ and disks/
# and to .venv, a copy of asm/ (a build may write there), and tools/maspsx.
# Nothing in the main checkout is changed, and nothing is downloaded.
set -euo pipefail

[ $# -ge 2 ] && [ $# -le 3 ] || { sed -n '2,7s/^# \{0,1\}//p' "$0"; exit 2; }
main=$(cd "$(dirname "$(git rev-parse --path-format=absolute --git-common-dir)")" && pwd)
to=$(realpath -m "$1") branch=$2 start=${3:-master}
[ ! -e "$to" ] || { echo "$to is there already" >&2; exit 1; }

if git show-ref --verify --quiet "refs/heads/$branch"; then
    git worktree add "$to" "$branch"
else
    git worktree add -b "$branch" "$to" "$start"
fi
cd "$to"

# Links to files, in folders of our own: a tool that adds a file does not write into the main checkout.
for dir in bin disks/blb disks/pal; do
    [ -d "$main/$dir" ] || { echo "warning: $main/$dir is missing" >&2; continue; }
    mkdir -p "$dir"
    for file in "$main/$dir"/*; do
        [ ! -f "$file" ] || [ -e "$dir/${file##*/}" ] || ln -s "$file" "$dir/"
    done
done
[ ! -d "$main/.venv" ] || [ -e .venv ] || ln -s "$main/.venv" .venv

# asm/ follows from the splat configuration: only copy it if that is the same.
if [ -d "$main/asm" ] && cmp -s "$main/SLES_010.90.yaml" SLES_010.90.yaml; then
    cp -r "$main/asm" asm
    touch SLES_010.90.ld        # newer than the configuration, or make extracts it all again
else
    echo "asm/ is not copied; make will extract it"
fi

if [ -e "$main/tools/maspsx/maspsx.py" ]; then
    git -c protocol.file.allow=always -c "submodule.tools/maspsx.url=$main/tools/maspsx" \
        submodule update --init --quiet tools/maspsx
else
    echo "warning: run git submodule update --init tools/maspsx" >&2
fi

echo "Ready: $to ($branch). There: make port, make check"
