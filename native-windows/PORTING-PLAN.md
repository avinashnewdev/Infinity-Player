# Infinity Player — Native Windows Port

## Non-negotiable requirements
- Keep the existing main branch and browser/PWA release unchanged.
- Build the Windows edition on the separate native-windows branch.
- No WebView, Chromium, Electron, browser control, or HTML rendering in the Windows app.
- Recreate the existing interface from index.html and CSS as the visual/interaction specification. Preserve layout, typography, colours, gradients, glass effects, icons, animations, navigation, player controls and responsive behaviour. Do not redesign.
- Replace browser media playback with a native playback service.

## Repository audit (2026-12-10)
- Main app is a 471 KB index.html with inline CSS and 16 inline script blocks.
- Existing browser integrations include HLS.js, YouTube iframe playlist support, browser HEVC capability probing, HTMLMediaElement tracks and Web Audio processing.
- offline-codec-engine.js is a browser adapter, not a bundled decoder.
- video-codec-compat.js probes support; it does not decode HEVC.
- iptv-audio.js uses browser/HLS.js audio-track APIs.
- youtube-playlists.js creates YouTube embed URLs, not a native decoder or stream backend.

## Native architecture
- Qt 6 Widgets and C++ for native Windows windowing and interface. Qt Widgets does not embed a browser.
- libVLC as the media engine. Codec support depends on the exact VLC build and shipped plugins.
- HEVC/H.265 hardware decode can be used only when supported by the packaged libVLC modules, GPU and driver. Software fallback depends on included codec modules.
- Native Windows file/video window integration and native HTTP/HLS/M3U8 playback through supported libVLC protocols.
- YouTube iframe cannot be retained in a no-WebView application. Any replacement must use a compliant supported API/integration; do not assume direct stream extraction is permitted or stable. DRM-protected services may not play.

## Initial implementation committed
- Added CMake project definition under native-windows.
- Added a Qt application entry point and native main window.
- Added a libVLC controller with open, play, pause, stop and volume operations.
- Added a native child video surface and basic file picker.
- Added native build prerequisite notes.
- The first UI is only a minimal engineering scaffold. It is NOT the existing Infinity Player design and must be replaced/expanded before release.

## Remaining work
1. Inventory every existing screen, dialog, setting, navigation item, control, interaction and persisted key.
2. Port the complete visual interface without redesign and compare screenshots at matching sizes.
3. Complete the media service: duration/position, seeking, events, error states, playback speed, aspect/zoom, fullscreen, track discovery/selection and subtitles.
4. Implement local media library, playlists, recent history, favourites, profiles and settings persistence.
5. Implement M3U import, HLS/IPTV, alternate audio, robust URL/network error handling and test real streams.
6. Port equalizer and visualiser to a native audio processing/output path.
7. Decide and implement compliant online-video integrations; document limitations.
8. Package Qt, libVLC runtime and plugins; add installer/portable builds and diagnostics.
9. Verify HEVC software and hardware decode paths on real Windows hardware; verify audio, subtitles, tracks and network streams.
10. Run Windows CI/build, automated tests and clean-machine Windows 11 tests.

## Acceptance criteria
- No WebView/Chromium/Electron/browser runtime dependency.
- Original main branch remains unchanged.
- UI and supported functions match the existing app; no silent feature removal.
- HEVC is claimed only after successful sample playback and decoder-path verification.
- IPTV audio, multi-audio, subtitles, equalizer, fullscreen and supported online playback are tested.
- Installer and portable build start on a clean Windows 11 machine.
- Qt/libVLC/FFmpeg licensing and third-party service limitations are documented.

## Status — 2026-12-10
A separate native-windows branch exists and contains the initial CMake/Qt/libVLC scaffold. The GitHub files have been committed, but no Windows build has been run in this environment. The complete UI port, full feature migration, codec verification, packaging and final testing are NOT complete. Do not describe this branch as a finished native conversion.
