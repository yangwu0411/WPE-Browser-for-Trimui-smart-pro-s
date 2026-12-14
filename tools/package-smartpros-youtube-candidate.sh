#!/bin/sh
# Run in the Linux build VM with the completed stage, Mali browser and device launcher.
set -eu

if [ "$#" -ne 4 ]; then
    echo "Usage: $0 WEBKIT_STAGE_PREFIX MALI_BROWSER DEVICE_LAUNCHER OUTPUT_TAR" >&2
    exit 2
fi
stage=$1
browser=$2
launcher=$3
output=$4
tools=$(dirname "$(readlink -f "$0")")
app=/mnt/SDCARD/Apps/WPEVoice
candidate="$app/youtube-webkit-2.54.4"
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
build="$scratch/youtube-webkit-2.54.4"
helpers="libexec/wpe-webkit-2.0"
mkdir -p "$build/lib" "$build/$helpers"
install -m 644 "$tools/youtube-sample.js" "$build/youtube-buffer.js"
install -m 755 "$browser" "$build/wpe-candidate"
install -m 755 "$stage/lib/libWPEWebKit-2.0.so.1" "$build/lib/"
install -m 755 "$stage/$helpers/WPEWebProcess" "$build/$helpers/WPEWebProcess.native"
install -m 755 "$stage/$helpers/WPENetworkProcess" "$build/$helpers/"
install -m 755 "$tools/smartpros-candidate-web-process.sh" "$build/$helpers/WPEWebProcess"
install -m 755 "$tools/launch-smartpros-youtube-candidate.sh" "$scratch/launch-youtube-candidate.sh"

# The Mali app and helpers must resolve their own engine before the installed stable library.
paths="$candidate/lib:$app/lib:/usr/trimui/lib:/usr/lib:/lib64"
for binary in "$build/wpe-candidate" "$build/$helpers/WPEWebProcess.native" "$build/$helpers/WPENetworkProcess"; do
    patchelf --set-interpreter "$app/lib/ld-linux-aarch64.so.1" --force-rpath --set-rpath "$paths" "$binary"
done
test "$(grep -Fc './bin/wpe-mali-test' "$launcher")" -eq 1
sed -e 's/gstreamer-registry-voice6/gstreamer-registry-2544b/' \
    -e 's#^    "[$]browser" "[$]@" #    (cd youtube-webkit-2.54.4 \&\& exec ./wpe-candidate "$@") #' \
    -e 's#mali-dma-experiment/\$WPE_DISPLAY_BENCH.log#youtube-webkit-2.54.4/playback.log#' \
    -e 's#/mnt/UDISK/wpe-browser-display-bench#/mnt/UDISK/wpe-browser-youtube-2544#' \
    "$launcher" > "$scratch/launch-youtube-runtime.sh"
chmod 755 "$scratch/launch-youtube-runtime.sh"
sh -n "$scratch/launch-youtube-runtime.sh"
tar -C "$scratch" -cf "$output" youtube-webkit-2.54.4 launch-youtube-candidate.sh launch-youtube-runtime.sh
