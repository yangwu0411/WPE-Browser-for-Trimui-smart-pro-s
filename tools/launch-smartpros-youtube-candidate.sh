#!/bin/sh
# Install beside the existing WPEVoice launcher, outside its front-end configuration.
set -eu

app=$(dirname "$(readlink -f "$0")")
candidate="$app/youtube-webkit-2.54.4"
helpers="$candidate/libexec/wpe-webkit-2.0"
if [ ! -x "$candidate/wpe-candidate" ] ||
   [ ! -r "$candidate/lib/libWPEWebKit-2.0.so.1" ] ||
   [ ! -x "$helpers/WPEWebProcess" ] ||
   [ ! -x "$helpers/WPENetworkProcess" ]; then
    echo "Missing staged WebKit candidate files in $candidate" >&2
    exit 1
fi

export WEBKIT_EXEC_PATH="$helpers"
export WPE_DISPLAY_BENCH=dma
export WPE_TSP_CONSOLE=1
export WPE_TSP_WEBGL="${WPE_TSP_WEBGL:-0}"
export WPE_TSP_PLAY_YOUTUBE_IN_MPV=0
export WPE_TSP_AD_BLOCK=0
# Baseline uses the standard codec APIs without the upstream YouTube-specific override.
export WPE_TSP_HW_VIDEO_DECODE="${WPE_TSP_HW_VIDEO_DECODE:-0}"
unset WEBKIT_SKIA_ENABLE_CPU_RENDERING
exec "$app/launch-youtube-runtime.sh" "$@"
