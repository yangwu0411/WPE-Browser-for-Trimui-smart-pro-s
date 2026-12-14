#!/bin/sh
dir=$(dirname "$0")
if [ "$WPE_TSP_DEVICE" = smartpros ]; then
    if [ "${WPE_TSP_MALI_DMA_HEAP:-0}" = 1 ]; then
        unset WEBKIT_SKIA_ENABLE_CPU_RENDERING
    else
        export WEBKIT_SKIA_ENABLE_CPU_RENDERING=1
    fi
    export LD_LIBRARY_PATH="$dir/../../lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
    export LD_PRELOAD="$dir/../../smartpros-egl/libEGL.so.1${LD_PRELOAD:+:$LD_PRELOAD}"
fi
exec "$dir/WPEWebProcess.native" "$@"
