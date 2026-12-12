# Native UI and media validation — 2026-12-12

## CI checks
The Windows CI job compiles the Qt 6 / C++ application with MSVC, deploys Qt and VLC runtime files, creates the portable ZIP, compiles the Inno Setup installer, and uploads the resulting artifacts.

## Native UI port status
The native shell now has a left navigation rail and separate native pages for Home, Master Search, Audio, Video, Now Playing, Library, Equalizer, Settings, IPTV and Online Video. Search/list pages use the native profile store. The player remains a native Qt Widgets + libVLC surface; no WebView/Electron runtime is added.

## Functional scope
- Library, recent history and favourites have searchable management tabs and remove/clear actions.
- Profiles can be created, switched and deleted (Default is protected); each profile's library/history/favourites and playlist data are isolated.
- M3U export writes standard line breaks; M3U/M3U8 import and HLS URL playback are exposed in the native UI.
- Theme selection persists between Dark and Light.
- Zoom, aspect ratio, crop and visualizer controls are exposed.

## Manual gates — not asserted by CI
Real IPTV stream audio, multi-track selection, HEVC software/hardware decoding, GPU selection, clean Windows 11 install/uninstall, and end-user licensing compliance must be verified on target hardware and with the exact VLC plugin set. This CI run cannot prove those behaviours.
