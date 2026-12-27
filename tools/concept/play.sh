#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
export SKULLMONKEYS_BLB="$PWD/disks/blb/sles-01090.blb"
export PORT_ASSETS="$PWD/output/concept/playtest" PORT_LEVEL=14
export XDG_DATA_HOME="$PORT_ASSETS/home"
mkdir -p "$XDG_DATA_HOME/skullmonkeys"
if [ "${1:-}" = capture ]; then
 export SDL_VIDEODRIVER=offscreen PORT_NO_AUDIO=1 PORT_FAST=1 PORT_MAX_FRAMES=351 PORT_CAPTURE="$PORT_ASSETS/%04ld.ppm" PORT_CAPTURE_EVERY=5
 export PORT_AUTOINPUT="${PORT_AUTOINPUT:-160-216:2000,176-190:40,233-282:2000,244-257:40}"
fi
exec ../evil-engine-new/build/skullmonkeys
