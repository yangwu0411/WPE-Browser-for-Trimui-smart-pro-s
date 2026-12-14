#!/bin/sh
set -eu

helpers=$(dirname "$(readlink -f "$0")")
app=$(cd "$helpers/../../.." && pwd)
export LD_PRELOAD="$app/smartpro-s-egl/libEGL.so.1"
export LD_LIBRARY_PATH="$app/youtube-webkit-2.54.4/lib:$app/lib"
exec "$helpers/WPEWebProcess.native" "$@"
