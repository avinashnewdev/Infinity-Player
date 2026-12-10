# Infinity Player — Native Windows Port

## User requirements
- Preserve the existing Infinity Player design; do not redesign.
- No WebView, Chromium, Electron or embedded browser in the Windows app.
- Native Windows media playback, including supported internet streams and H.265/HEVC.
- Keep the existing web/PWA main branch unchanged.
- Deliver a private TXT completion report only after implementation and tests are actually complete.

## Repository audit
The existing app is a large single-page HTML/CSS/JavaScript application. Its current offline codec adapter uses browser media APIs; its HEVC file only probes browser support. IPTV audio routing relies on browser/HLS.js track APIs. The YouTube playlist helper builds iframe embed URLs. None of these is itself a native HEVC decoder.

## Native stack
- Qt 6 Widgets + C++ for native windowing and controls.
- libVLC for playback, subject to the VLC build's codec modules and plugins.
- HEVC hardware decode only when supported by packaged VLC modules, GPU and driver; software fallback only when the required decoder is present.
- Native local files and supported network/HLS URLs.
- YouTube iframe playback is incompatible with the no-WebView requirement. Any replacement must use a compliant supported integration; direct stream extraction is not assumed to be allowed or stable.

## Implemented on branch
- CMake project and Qt application entry point.
- Native window, video child surface, file picker and basic transport controls.
- libVLC media controller with open, play, pause, stop and volume.
- Seek/time display, audio/subtitle track enumeration and selection, fullscreen toggle.

## Still required before release
1. Complete inventory and native recreation of every original page, panel, modal, setting and visual state.
2. Screenshot/interaction parity testing against the original design.
3. Playlist, history, favourites, profiles and persistent settings.
4. Full IPTV/M3U import, HLS reconnect/error handling and real-world audio routing tests.
5. Native equalizer and visualiser.
6. Supported/compliant online-video integration or a clearly documented limitation.
7. Playback speed, aspect ratio, crop/zoom, video track selection and external subtitle loading.
8. Windows packaging of Qt, libVLC and plugins, installer and portable output.
9. Automated CI build plus real Windows 11 playback tests.
10. Validate HEVC sample playback and report the actual decoder/hardware path.

## Release acceptance criteria
- No WebView/Chromium/Electron runtime.
- Existing main branch unchanged.
- Original UI visually and functionally matched; no silent feature removal.
- HEVC claimed only after real sample playback and decoder path verification.
- IPTV audio, alternate tracks, subtitles, equalizer and fullscreen tested.
- Installer and portable build launch on a clean Windows 11 machine.
- Third-party licensing and codec/service limitations documented.

## Status
The native branch is an engineering work-in-progress. A scaffold and some playback controls exist. The complete UI port, several features, packaging and real Windows/HEVC tests remain outstanding. This is not a completed native conversion or release.
