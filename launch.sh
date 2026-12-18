#!/bin/sh
set -u
cd "$(dirname "$0")" || exit 1
umask 077
export SDL_VIDEODRIVER=evdev SDL_BANANA_PANELS=stack SDL_BANANA_TOP=${BANANA_TOP:-DSI-2}
export SDL_AUDIODRIVER=alsa
# libgamestream keeps its session in process-wide globals. Start a fresh process for another host.
while true; do
    ./moon
    result=$?
    [ "$result" = 42 ] || exit "$result"
done
