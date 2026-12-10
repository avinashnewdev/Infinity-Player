# Infinity Player — Native Windows Port

## Non-negotiable requirements
- Keep the existing `main` branch and browser/PWA release unchanged.
- Build the Windows edition on the separate `native-windows` branch.
- No WebView, Chromium, Electron, browser control, or HTML rendering in the Windows app.
- Recreate the current Infinity Player interface in Qt Quick/QML, using the current `index.html` and CSS as the visual/interaction specification. Preserve the existing layout, typography, colours, gradients, glass effects, icons, animations, navigation, player controls, and responsive behaviour. Do not redesign.
- Replace browser media playback with a native playback service.

## Repository audit (2026-12-10)
- Current default branch: `main`.
- Main application is a 471 KB `index.html` with inline CSS and 16 inline script blocks.
- Existing browser integrations include HLS.js, YouTube playlist URL parsing/embed support, browser MediaCapabilities HEVC probing, HTMLMediaElement audio/subtitle tracks, and Web Audio visualisation/equalizer code.
- `js/vlc/offline-codec-engine.js` explicitly falls back to HTMLMediaElement and states that it is not a decoder. It only delegates to `window.vlcNative` if an external host exists.
- `js/vlc/video-codec-compat.js` probes browser/OS HEVC support; it does not provide HEVC decoding.
- `js/vlc/iptv-audio.js` uses HLS.js/browser audio-track APIs.
- `js/vlc/youtube-playlists.js` builds YouTube iframe embed URLs. This is not a native YouTube stream extractor.
- The current repository has no Qt/C++ native application target or native playback backend.

## Proposed native stack
- Qt 6 / Qt Quick (QML) for native Windows windowing and rendering. QML is not a WebView.
- C++ application/services layer.
- libVLC as the primary playback engine; its FFmpeg-based demux/codec pipeline provides broad format support including HEVC when the packaged build includes the required modules.
- Hardware decode enabled where supported (D3D11VA/DXVA2, subject to GPU/driver and libVLC build support); software fallback where appropriate.
- Native filesystem, playlist, subtitle, audio-track, video-track, playback, volume, seek, fullscreen, and settings services.
- Network playback for supported HTTP(S), HLS/M3U8, and other protocols supported by the selected libVLC build.
- YouTube support must use a compliant supported integration/API. YouTube iframe playback cannot be retained because it is a browser component; direct stream extraction must not be assumed to be stable or permitted. DRM-protected services may not be playable.

## Porting workstreams
1. Freeze and document the existing UI: inventory every screen, dialog, setting, navigation item, player control, interaction, persisted key, and visual state.
2. Build the Qt 6/QML Windows shell and reproduce the UI from the existing HTML/CSS without redesign.
3. Implement a C++ media service around libVLC, including lifecycle, events, error handling, audio/subtitle tracks, seek, volume, playback speed, aspect/zoom, and fullscreen.
4. Implement local media/library/playlist persistence and migration of existing browser storage where exportable.
5. Implement network/HLS/IPTV playback and track selection; test audio routing and stream edge cases.
6. Port equalizer and visualiser using native audio output/analysis capabilities; do not leave controls as decorative placeholders.
7. Implement online integrations individually, documenting API, authentication, terms, and DRM limitations.
8. Add Windows packaging, runtime dependencies, installer/portable output, signing guidance, and clean-machine testing.
9. Run automated tests and manual playback tests across representative codecs, containers, audio tracks, subtitles, HLS streams, GPU decode paths, and Windows versions.
10. Compare screenshots and interaction flows against the original app; fix visual regressions before release.

## Acceptance criteria
- No WebView/Chromium/Electron/browser runtime dependency in the Windows executable.
- Original browser/PWA app on `main` remains unchanged.
- Native app reproduces the existing UI and all supported user-facing functions; no silent feature removal.
- HEVC/H.265 playback verified with both hardware and software decode paths where supported. Report actual decoder and GPU path in diagnostics; never label a capability as working without a playback test.
- IPTV audio, multi-audio, subtitles, equalizer, fullscreen, and online playback tested.
- Release installer and portable build start on a clean Windows 11 machine.
- Known limitations and licensing notices for Qt, libVLC, FFmpeg components, and third-party online services are documented.

## Status
Planning/audit only. The branch is created, but the native application has not yet been implemented or built. Do not describe this branch as a completed native conversion until the acceptance criteria above are met.
