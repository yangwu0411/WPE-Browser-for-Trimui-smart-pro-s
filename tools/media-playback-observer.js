// Run in the browser inspector. Reports media state without modifying the player or its requests.
(() => {
    const video = document.querySelector("video.html5-main-video") ?? document.querySelector("video");
    if (!video) {
        console.info("[media-observer] No video element found");
        return;
    }

    const events = ["playing", "pause", "waiting", "stalled", "seeking", "seeked", "resize", "error", "ended"];
    const started = performance.now();

    function record(event) {
        const buffered = [];
        for (let index = 0; index < video.buffered.length; index++) {
            buffered.push([video.buffered.start(index), video.buffered.end(index)]);
        }
        const quality = video.getVideoPlaybackQuality?.();
        console.info("[media-observer] " + JSON.stringify({
            event,
            elapsedMs: Math.round(performance.now() - started),
            position: video.currentTime,
            buffered,
            width: video.videoWidth,
            height: video.videoHeight,
            readyState: video.readyState,
            networkState: video.networkState,
            paused: video.paused,
            seeking: video.seeking,
            totalFrames: quality?.totalVideoFrames,
            droppedFrames: quality?.droppedVideoFrames,
            errorCode: video.error?.code,
        }));
    }

    const onEvent = event => record(event.type);
    for (const name of events)
        video.addEventListener(name, onEvent);
    const interval = setInterval(() => record("sample"), 2000);
    record("start");

    return () => {
        clearInterval(interval);
        for (const name of events)
            video.removeEventListener(name, onEvent);
        record("stop");
    };
})();
