(() => {
    if (window.PerformanceObserver?.supportedEntryTypes?.includes("resource")) {
        const observer = new PerformanceObserver(list => {
            for (const entry of list.getEntries()) {
                const url = new URL(entry.name);
                if (!url.hostname.endsWith(".googlevideo.com") || url.pathname !== "/videoplayback")
                    continue;
                // Cross-origin timing restrictions can hide status and byte counts.
                console.info("[media-request] " + JSON.stringify({
                    endMs: Math.round(entry.responseEnd),
                    durationMs: Math.round(entry.duration),
                    status: entry.responseStatus || null,
                    bytes: entry.encodedBodySize || null
                }));
            }
        });
        observer.observe({ type: "resource", buffered: true });
    }
    let count = 0;
    setInterval(() => {
        const video = document.querySelector("video.html5-main-video") || document.querySelector("video");
        if (!video) {
            if (++count % 5 === 0)
                console.info("[sample] no video");
            return;
        }
        let ahead = 0;
        for (let i = 0; i < video.buffered.length; i++) {
            if (video.buffered.start(i) <= video.currentTime && video.currentTime <= video.buffered.end(i))
                ahead = video.buffered.end(i) - video.currentTime;
        }
        const quality = video.getVideoPlaybackQuality?.();
        console.info("[sample] " + JSON.stringify({
            atMs: Math.round(performance.now()),
            seconds: Math.round(video.currentTime * 10) / 10,
            ahead: Math.round(ahead * 10) / 10,
            height: video.videoHeight,
            paused: video.paused,
            ready: video.readyState,
            frames: quality?.totalVideoFrames,
            dropped: quality?.droppedVideoFrames,
            error: video.error?.code
        }));
    }, 2500);
})();
