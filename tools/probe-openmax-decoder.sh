#!/bin/sh
# Run with a temporary directory containing gst-launch-1.0, libgstomx.so,
# libgstallocators-1.0.so.0 and test720.mp4. The browser package supplies GLib.
set -eu
app=${1:?browser installation path required}
lab=${2:?temporary test directory required}

mkdir -p "$lab/vendor"
for lib in libvdecoder.so libMemAdapter.so libVE.so libvideoengine.so libcdc_base.so libawh264.so; do
    ln -sf "/usr/lib/$lib" "$lab/vendor/$lib"
done

cat > "$lab/gstomx.conf" <<'CONFIG'
[omxh264dec]
type-name=GstOMXH264Dec
core-name=/usr/lib/libOmxCore.so
component-name=OMX.allwinner.video.decoder.avc
rank=257
in-port-index=0
out-port-index=1
hacks=event-port-settings-changed-ndata-parameter-swap;event-port-settings-changed-port-0-to-1;no-disable-outport
CONFIG

chmod 700 "$lab/gst-launch-1.0"
ulimit -c 0
GST_OMX_CONFIG_DIR="$lab" GST_PLUGIN_SYSTEM_PATH="$app/lib/gstreamer-1.0" \
GST_PLUGIN_PATH="$lab" GST_REGISTRY_FORK=no GST_REGISTRY="$lab/registry" \
GST_DEBUG=2 GST_DEBUG_NO_COLOR=1 \
    "$app/lib/ld-linux-aarch64.so.1" --library-path "$lab:$lab/vendor:$app/lib:/usr/trimui/lib:/usr/lib" \
    "$lab/gst-launch-1.0" -v filesrc location="$lab/test720.mp4" ! qtdemux ! h264parse ! omxh264dec ! fakesink sync=false \
    > "$lab/result.log" 2>&1 &
pipeline=$!
( sleep 18; kill -KILL "$pipeline" 2>/dev/null || : ) &
timer=$!
result=0
wait "$pipeline" || result=$?
kill "$timer" 2>/dev/null || :
tail -32 "$lab/result.log"
exit "$result"
