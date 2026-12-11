# Infinity Player — Native Windows Port

## Requirements
- Preserve the existing Infinity Player design; do not redesign.
- No WebView, Chromium, Electron or embedded browser in the Windows app.
- Native local and supported network playback; HEVC/H.265 only when packaged decoder modules and target hardware support it.
- Keep the existing web/PWA main branch unchanged.
- Provide a private TXT completion report only after real implementation and testing.

## Audit findings
The current app is a large HTML/CSS/JavaScript single-page application. Its offline codec adapter uses browser media APIs; the HEVC helper only probes browser support; IPTV audio uses browser/HLS.js track APIs; and the YouTube playlist helper creates iframe embed URLs. None is a native decoder. The YouTube iframe route conflicts with the no-WebView requirement.

## Native architecture
Qt 6 Widgets + C++ provides native Windows windowing and controls. libVLC is the media engine. Codec and protocol support depends on the exact libVLC build and installed plugins. Hardware decoding is selected automatically where available, but must be verified on the target GPU/driver. YouTube needs a compliant non-iframe integration; direct stream extraction is not assumed stable or permitted.

## Implemented on native-windows
- CMake native project and Qt application entry point.
- Native Windows main window and video output surface.
- libVLC controller for local files and supported network media URLs.
- Play, pause, stop, volume, seeking and elapsed/duration display.
- Audio, video and subtitle track enumeration/selection.
- External subtitle file loading.
- Playback speed presets and fullscreen toggle.
- Native libVLC 10-band audio equalizer with enable/disable, flat reset and saved band settings.
- Persistent audio preferences for volume and equalizer state/bands via QSettings.
- Network URL input dialog.
- Persistent playlist dock with local media and M3U/M3U8 import, EXTINF labels, HLS manifest entries, previous/next navigation, automatic next-track advance on libVLC end-of-media event, repeat-playlist option, clear playlist action, JSON persistence, and saved native window/dock layout, and native keyboard shortcuts for open, URL, play/pause, fullscreen and playlist.
- PowerShell Windows build/deployment helper.
- Windows GitHub Actions workflow using Qt 6 and an official VLC 3.0.24 SDK/runtime archive with SHA-256 verification.

## Outstanding before release
1. Port every original screen, panel, modal, setting, control, animation and interaction; exact visual parity is not done.
2. Port playlists, media library, history, favourites, profiles and persistent settings.
3. Implement full M3U/IPTV management, playlist item navigation, resilient HLS handling and test real user streams.
4. Implement native visualiser; verify the new equalizer against real audio on Windows.
5. Implement aspect ratio, zoom/crop and remaining player functions.
6. Choose a compliant online-video integration; document service limitations.
7. Bundle Qt, libVLC and required plugins; create installer and portable build.
8. Confirm the Windows CI workflow runs and passes.
9. Verify HEVC test files on software and hardware decode paths; report actual decoder/GPU path.
10. Review Qt, libVLC/FFmpeg and codec licensing before redistribution.

## Acceptance criteria
No browser runtime; original main branch unchanged; original UI visually and functionally matched; supported features migrated without silent removal; HEVC verified by real sample playback; IPTV audio, multi-track, subtitles, equalizer and fullscreen tested; installer and portable build launch on clean Windows 11; licensing documented.

## Status
Work in progress, not a finished conversion. The native scaffold has local/network open, transport, seek, volume, track controls, external subtitles, speed, fullscreen, a native 10-band equalizer with saved settings, and build automation. Full UI parity, complete feature migration, packaging and real Windows/HEVC testing remain outstanding.
