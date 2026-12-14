#!/bin/bash
# Supply the clean ARM64 runtime, staged engine prefix and a new output directory.
set -euo pipefail
cd "$(dirname "$0")/.."
runtime=${1:?missing runtime}
stage=${2:?missing staged engine}
out=${3:?missing output}/WPESmart
prefix=/mnt/SDCARD/Apps/WPESmart
mkdir "$out"
cp -R "$runtime"/{lib,share,mpv,licenses} "$out/"
mkdir "$out/bin" "$out/smartpros-egl"
cp "$runtime"/bin/{yt-dlp,ytp} "$out/bin/"
cp app/{config.json,icon.png,launch.sh,settings.default.conf} "$out/"
cp LICENSE "$out/licenses/"
pc=$(mktemp -d)
trap 'rm -rf "$pc"' EXIT
for file in "$stage"/lib/pkgconfig/*.pc; do
    sed -E "s#/mnt/SDCARD/Apps/WPE(Voice|Smart)#$stage#g" "$file" > "$pc/$(basename "$file")"
done
export PKG_CONFIG_PATH="$pc"
pkg-config --exact-version=2.54.4 wpe-webkit-2.0
aarch64-linux-gnu-gcc-12 -O2 -Wall -mcpu=cortex-a53 -o "$out/bin/wpe-tsp" \
    app/{browser,osk,menu,downloads,player,dmabuf,ytdlp,hid,settings,favorites}.c \
    -I/usr/include/SDL2 -I/work/sysroot-device/include -D_REENTRANT \
    $(pkg-config --cflags --libs wpe-webkit-2.0 wpe-platform-2.0) \
    -L/work/sysroot-device/lib -lSDL2 -lSDL2_ttf -lxkbcommon -lm -ldl -Wl,--allow-shlib-undefined
aarch64-linux-gnu-gcc-12 -O2 -shared -fPIC -Wl,-soname,libEGL.so.1 -o "$out/smartpros-egl/libEGL.so.1" app/smartpros-egl.c -ldl -pthread
patchelf --add-needed libmali.so.0 "$out/smartpros-egl/libEGL.so.1"
cp -L "$stage/lib/libWPEWebKit-2.0.so.1" "$out/lib/"
cp -R "$stage/libexec" "$out/"
cp "$stage/lib/wpe-webkit-2.0/injected-bundle/libWPEInjectedBundle.so" "$out/lib/wpe-webkit-2.0/injected-bundle/"
helpers="$out/libexec/wpe-webkit-2.0"
mv "$helpers/WPEWebProcess" "$helpers/WPEWebProcess.native"
install -m 755 app/web-process.sh "$helpers/WPEWebProcess"
for binary in "$out/bin/wpe-tsp" "$helpers/WPEWebProcess.native" "$helpers/WPENetworkProcess"; do
    patchelf --set-interpreter "$prefix/lib/ld-linux-aarch64.so.1" "$binary"
done
for binary in "$out/bin/wpe-tsp" "$helpers/WPEWebProcess.native" "$helpers/WPENetworkProcess" "$out/lib/libWPEWebKit-2.0.so.1" "$out/lib/wpe-webkit-2.0/injected-bundle/libWPEInjectedBundle.so"; do
    patchelf --force-rpath --set-rpath "$prefix/lib:/usr/trimui/lib:/usr/lib:/lib64" "$binary"
done
# Relocate the original staging prefix in the prebuilt dependencies without changing ELF offsets.
python3 - "$out" <<'PY'
from pathlib import Path
import sys
for p in Path(sys.argv[1]).rglob('*'):
    if p.is_symlink():
        raise ValueError(p)
    if p.is_file():
        data = p.read_bytes()
        if b'/mnt/SDCARD/Apps/WPEVoice' in data:
            p.write_bytes(data.replace(b'/mnt/SDCARD/Apps/WPEVoice', b'/mnt/SDCARD/Apps/WPESmart'))
PY
