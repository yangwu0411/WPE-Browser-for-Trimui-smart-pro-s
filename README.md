# WPE Browser for Trimui smart pro s

TrimUI Smart Pro S（A523 / Mali-G57）掌机浏览器，基于 Stanislav Matveyev（matweew）的 [WPE Browser](https://github.com/matweew/wpe-tsp) v0.3.2。Smart Pro S 适配由 [yangwu0411](https://github.com/yangwu0411) 发布。

**[下载预览版 · Releases](https://github.com/yangwu0411/WPE-Browser-for-Trimui-smart-pro-s/releases)**

## 安装

1. 在 Releases 中下载文件名以 `WPE-Browser-for-Trimui-smart-pro-s` 开头的 ZIP。
2. 解压，将整个 `WPESmart` 文件夹复制到 SD 卡的 `Apps` 目录。确认路径为 `Apps/WPESmart/config.json`。启动程序依赖这个目录名。
3. 安全弹出 SD 卡，插回掌机。联网后刷新应用列表，打开 **WPE Browser for Trimui smart pro s**。

浏览器使用独立配置目录 `/mnt/UDISK/wpe-browser-smartpros`。首次使用需要自行登录网站。升级前请先保存原有的 WPESmart 文件夹。

## 本版特性与限制

- WPE WebKit 2.54.4，启用 WebCodecs。默认以 1280 × 720 渲染，使用 Mali GPU 和 DMA-BUF 在进程间传递画面。
- Smart Pro S 开发版的本地滚动测试约为 58–63 fps，CPU 绘制对照约为 10–12 fps。本地 720p30 测试视频循环播放 125 秒，约为 30 fps。实际网页表现随内容变化。
- 视频使用软件解码。A523 专用硬件解码仍在开发，WebGL 默认关闭。
- **YouTube 已知问题**　部分视频在约 60 秒后停止缓冲。桌面模式可能触发内存保护。浏览器内 720p 连播 15 分钟尚未通过测试。
- 当前发布包仅针对 Smart Pro S。上游原版说明和按键操作见 [UPSTREAM.md](UPSTREAM.md)。

## English

Download the preview ZIP from [Releases](https://github.com/yangwu0411/WPE-Browser-for-Trimui-smart-pro-s/releases). Copy the extracted `WPESmart` folder into `Apps` on the SD card. Keep the folder name and refresh the launcher. This build targets the TrimUI Smart Pro S and uses its own browser profile.

WPE WebKit 2.54.4 includes WebCodecs. Mali DMA-BUF presentation runs at 1280 × 720. Video decoding uses software. WebGL is disabled by default. YouTube playback can stall after about one minute and desktop pages can exceed available memory.

## Source and credits

The original browser is by Stanislav Matveyev. See the [MIT license](LICENSE), [third-party notices](licenses/README.md), [rendering tests](docs/smart-pro-s-rendering.md) and [playback observations](docs/smart-pro-s-youtube.md). The release includes third-party notices under `WPESmart/licenses`.

Build in the upstream ARM64 builder with the SDL sysroot described in [UPSTREAM.md](UPSTREAM.md). Use the [2.54.4 source archive](https://wpewebkit.org/releases/wpewebkit-2.54.4.tar.xz) and this repository's patches. For a runtime base, extract the preview ZIP and supply its WPESmart directory. The packaging script rebuilds the browser, EGL shim and launchers and installs the staged engine.

```sh
export WEBKIT_VERSION=2.54.4 WEBKIT_INSTALL_PREFIX=/mnt/SDCARD/Apps/WPESmart
export WEBKIT_TARBALL_SHA256=1c26f099933666c14a87424907a67b0cb08263e8ea7c7065af644817c05051f7
export WEBKIT_ENABLE_WEB_CODECS=ON WEBKIT_USE_GSTREAMER_WEBRTC=ON
export WEBKIT_ENABLE_WEB_RTC=ON WEBKIT_ENABLE_MEDIA_STREAM=ON WEBKIT_ENABLE_MEDIA_RECORDER=ON
scripts/build-webkit.sh
mkdir -p /work/release
scripts/package-smartpros.sh /work/runtime-base/WPESmart /work/build/stage/mnt/SDCARD/Apps/WPESmart /work/release
```
