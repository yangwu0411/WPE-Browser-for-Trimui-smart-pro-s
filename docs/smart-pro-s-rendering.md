# Smart Pro S rendering

The A523 firmware exposes Mali-G57 EGL with surfaceless contexts and DMA-BUF import. The device does not advertise Mesa DMA-BUF export. The experiment allocates linear frames from `/dev/dma_heap/system`, imports them in WebKit, and hands the descriptors to the SDL consumer over WPE's existing DMA-BUF transport. The PowerVR ION path remains available through its existing setting.

Enable the A523 experiment for a packaged build with `WPE_TSP_MALI_DMA_HEAP=1`. Its default render size is 1280×720. The ordinary Smart Pro S launch keeps its CPU rendering profile. The A523 SDL path corrects the framebuffer channel ordering at EGL image import. The three color patches in `tools/display-benchmark.html` are checked by the opt-in `WPE_TSP_FRAME_PROBE=1` instrumentation.

For a reproducible 720p test, generate a sample beside `tools/video-benchmark.html`:

```sh
ffmpeg -f lavfi -i testsrc2=size=1280x720:rate=30 -t 8 \
  -c:v libx264 -preset ultrafast -pix_fmt yuv420p -an tools/test720.mp4
```

Open the benchmark pages locally on the device. Use `WPE_TSP_STATS=1` to record frame delivery and upload throughput. The unmodified browser does not log the embedded video page's JavaScript counters without the diagnostic message bridge, so compare shell frame logs and observable playback as well.

The firmware exposes an AVC OpenMAX component that can be enumerated with `tools/omx-component-probe.c`. Test it with `tools/probe-openmax-decoder.sh` before assigning it a browser decoder rank. The firmware FFmpeg V4L2 wrapper reports no matching device, and the original A133P Cedar decoder failed to produce frames on this firmware.

## Smart Pro S results

- The vendor EGL driver accepted both system and reserved DMA heaps. A second EGL context independently read back the pixel written by the first context.
- At 1280×720, the scrolling workload delivered about 10–12 presented frames per second with CPU rendering and 58–63 with the Mali DMA heap. The latter showed no CPU frame uploads.
- The initial Mali import reversed red and blue. Correcting import format reproduced the CPU renderer's three control colors exactly.
- The local 720p30 sample looped for 125 seconds at about 30 presented frames per second with the corrected route, with no reported low-memory termination or DMA import failure. This benchmark uses software video decoding.
- YouTube's server previously stopped supplying usable media on WPE sessions. The rendering benchmark only verifies the device's browser video path with a local file.

External references

- [Allwinner GStreamer and OpenMAX integration guide](https://docs.allwinnertech.com/docs/soc/a733-aiot-linux/software-development/multimedia-system/gstreamer-development-guide/)
- [TG5050 vendor Mali/GBM bring-up](https://github.com/Ultramarine-Linux/ultramarine-handheld)
