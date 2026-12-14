# Smart Pro S YouTube playback

The rollback point for rendering is the tag `smart-pro-s-mali-stable-2026-12-12`.
The engine comparison uses its own source, build and staging directories.

## Observations

| Platform | YouTube playback | Standards probe |
| --- | --- | --- |
| Smart Pro S, Mali stable | Stops after roughly one minute of media following playback start or a seek | MSE, Managed Media Source, Wasm, Web Crypto and streaming Fetch work. WebCodecs and WebGL contexts are unavailable. |
| Brick Pro, original browser | User reproduced the same interruption | Device comparison pending. |
| Mac | User reports continuous playback | A separate system WKWebView probe supports WebCodecs and reads the rendered test color through WebGL and WebGL 2. |

On Smart Pro S the normal phase saw HTTP 200 media-delivery responses with hundreds of KB to over a MB of payload and corresponding MSE appends. During the failed phase HTTP 200 responses completed with 89 bytes of control data and no media payload. The last buffered range stopped at about 60 seconds and playback exhausted it. This locates the immediate interruption before decoding and rendering. The response alone does not establish which browser capability influenced server behavior.

Enabling WebGL in the Mali runtime reaches ANGLE, which reports “Failed to get system egl display”. Both WebGL context probes still return false. The native compositor's EGL display and ANGLE's dynamically loaded EGL path should be tested independently.

## Candidate comparison

Build WPE WebKit 2.54.4 with WebCodecs enabled. Keep the existing Mali compositor and media settings. Run `tools/web-platform-probe.html` before testing YouTube to record which browser APIs the candidate actually exposes. Hold the browser identity and the normal site validation flow constant.

Use the same long video at 720p on each device. In an inspector, evaluate `tools/media-playback-observer.js` to sample clock, buffered ranges, resolution and dropped frames, and to record pause, seek and waiting events. The returned function stops capture. For network comparisons record status, byte counts and timing without storing account identifiers, cookies, full URLs or request bodies. Compare the initial playback window and the minute around any interruption.

Verify a continuous 15-minute run at 720p, then pause, resume and seek backward and forward. Check audio-video sync with content that has clear sound and picture cues. A synthetic MSE or WebGL test verifies the corresponding browser capability only.
