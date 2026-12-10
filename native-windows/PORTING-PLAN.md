# Infinity Player — Native Windows Port

## Requirements
- Preserve existing app design; do not redesign.
- No WebView, Chromium, Electron or embedded browser in Windows app.
- Native playback for local files and supported network streams, with H.265/HEVC when decoder modules and system support it.
- Keep original web/PWA main branch unchanged.
- Deliver a private TXT report only after final implementation and real tests.

## Audit
The current application is a large HTML/CSS/JavaScript single-page app. The offline codec adapter uses browser media APIs; HEVC helper only probes browser support; IPTV audio uses browser/HLS.js track APIs; YouTube playlist helper creates iframe embed URLs. These are not native decoder implementations.

## Native stack
Qt 6 Widgets + C++ for native UI; libVLC for media playback. Hardware decoding is conditional on libVLC modules, GPU and driver. Native HTTP/HLS support is conditional on libVLC build/protocol support. YouTube iframe is incompatible with the no-WebView requirement; only a compliant supported integration can replace it.

## Implemented scaffold
- CMake native Windows project, Qt application entry point and native video surface.
- libVLC controller: open local/network media, play, pause, stop, volume, seek/time.
- Audio, subtitle and video track enumeration/selection.
- External subtitle file loading.
- Playback speed presets.
- Fullscreen toggle.
- Basic dark visual styling only.

## Outstanding before release
1. Port every original screen, panel, modal, setting, control and interaction; exact visual parity is not done.
2. Port playlists, library, history, favourites, profiles and settings persistence.
3. Implement full M3U/IPTV workflow, resilient HLS networking and test real user streams.
4. Implement native equalizer and visualiser.
5. Implement aspect/zoom/crop controls and remaining player functions.
6. Choose a compliant online-video integration; document service limitations.
7. Bundle Qt, libVLC and all required plugins; create installer and portable build.
8. Run Windows CI and real Windows 11 playback tests.
9. Verify HEVC samples on software and hardware paths and report the actual decoder.
10. Review Qt/libVLC/FFmpeg and codec licensing before redistribution.

## Acceptance criteria
No browser runtime; original main branch unchanged; UI and supported features visually/functionally matched; H.265 verified by real sample playback; IPTV audio, multi-track, subtitles, equalizer and fullscreen tested; installer and portable build run on clean Windows 11; licensing documented.

## Status
Work in progress. Native scaffold includes basic playback, seeking, tracks, subtitles, speed and fullscreen. Full UI parity, several features, packaging and real hardware/codec tests remain outstanding. Not a finished release.
