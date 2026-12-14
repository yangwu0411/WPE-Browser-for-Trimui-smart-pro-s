#!/bin/sh
set -eu
launcher=/mnt/SDCARD/Apps/WPEVoice/launch-youtube-candidate.sh
if [ "$#" -eq 0 ]; then
    set -- https://www.youtube.com/
fi
exec "$launcher" "$@"
