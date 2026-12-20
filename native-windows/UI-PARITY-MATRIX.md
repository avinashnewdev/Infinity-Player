# Infinity Player — Original UI to Native Windows parity matrix

A report based on native branch merge commit `d0bfb9d29c866d61029400cfd6ba47cbc9d928e5` (2026-12-17); it also tracks the separate online-lyrics implementation PR. This is an engineering gap list, not a completion claim.
Reference UI: `main/index.html` at `0fb9e6cfbe94491c392e46f007af3f71610d33a7`.
This is an engineering gap list, not a completion claim. The original web/PWA branch is read-only for this work.

## Screen-by-screen comparison

| Original screen / workflow | Native implementation found | Remaining parity work | Status |
|---|---|---|---|
| Home / greeting / moods / recently-added / recently-played / playlist cards | Scrollable native Home with Library/History/Favourites counts, mood-to-EQ shortcuts, Daily Mix action, Continue card, saved Audio/Video playlists, horizontal Recently Added artwork rail and Recently Played list; artwork decoding remains capped at eight images per refresh | Match original feature-card/artwork mosaic, animations and final responsive spacing on Windows 11 | Partial |
| Master Search | Native source-scoped search across Library/Recently played/Favourites, exclusive All/Audio/Video/Other/Playlists pills, media A–Z/Z–A sort and empty state; Playlists searches active-profile saved Audio/Video playlist names and supports queue load/delete with confirmation | Add Artists & Albums tag indexing/grouping and original grouped result sections/loading states; validate responsive chips on Windows 11 | Partial |
| Audio | Native audio navigation, parent-folder/online-host browsing, name sorting and responsive Qt icon-grid cover cards with bounded sidecar artwork/fallback icons | Match original artist/album metadata grouping and richer playlist actions; validate large libraries on Windows 11 | Partial |
| Video | Native video navigation, parent-folder/online-host browsing, name sorting and responsive Qt icon-grid poster cards with bounded sidecar artwork/fallback icons | Match original poster/artwork rails and playback actions; validate large libraries on Windows 11 | Partial |
| Now Playing / full player | Native libVLC video surface, transport bar, seek/volume/playback speed, audio/video/subtitle track selectors, external subtitles, synchronized lyrics, fullscreen controls that auto-hide after 5 seconds, always-on-top mini-player, persisted aspect ratio/crop and zoom | Match original player layout, gesture seek/volume, four-edge stretch controls, original overlay/drawer states and OS-level PiP behavior; validate all controls on Windows 11 | Partial |
| Queue / playlists | Native playlist dock, M3U import/export, reorder, repeat, next/previous, shuffle, profile-scoped named Audio/Video playlists and dedicated Playlists navigation page with type/search/load/save/rename/delete/M3U8 export | Match original playlist-card artwork, cover editing and full queue interaction parity | Partial |
| Lyrics | Native same-name `.lrc`, `.srt`, `.vtt` and `.txt` sidecars; manual picker; LRCLIB HTTPS search and selected-record fetch; synchronized LRC preferred, static plain-text fallback, UTF-8/BOM handling and 2 MB cap | Match the original online-lyrics UI; validate search accuracy, cue timing, empty/malformed records and real playback updates on Windows 11 | Partial |
| Equalizer / Audio output | Native 10-band libVLC equalizer, persistent preamp and sliders, bounded custom preset save/load/delete, audio output device enumeration/selection and persisted preference | Match bypass and test signal; validate Bluetooth/USB/system-default routing with physical audio output | Partial |
| Settings — General & Appearance | Native Dark/Light theme, Full/Reduced/Solid glass, Aurora Purple/Mint/Rose accent, VLC spectrum toggle, hardware/software decode selector, audio output device picker and network-buffer settings | Add original custom background colour/wallpaper, click sound, motion-wave preferences and verify every persisted setting on Windows 11 | Partial |
| Settings — Music | Native Music Settings page with 7 EQ presets (Flat, Bass Boost, Vocal, Rock, Pop, Classical, Night Mode), Custom mode and session sleep timer | Match all original music controls; add custom preset save/delete, preamp and verify supported behavior for crossfade/pitch controls before exposing them | Partial |
| Settings — Profile & Folders | Native create/switch/delete profile dialog, profile-isolated library/history/favourites/playlists and Continue resume state, one-time legacy resume migration to Default, validated 512px avatar PNG, editable display name and bio; saved Library roots are profile-scoped with Add & scan, Rescan selected and non-destructive Forget actions, and `.ipprofile` backups restore folder registrations | Match original profile modal, complete profile settings parity and remaining folder-workflow details; verify folder dialog behavior on Windows 11 | Partial |
| IPTV / M3U / M3U8 | Native local/remote M3U import, export, channel metadata, named playlists, capped HLS reconnect backoff and audio-track refresh on libVLC elementary-stream add/remove events | Match original IPTV management UI; validate provider audio, alternate rendition switching, subtitles, reconnect recovery and channel artwork on Windows 11; CI adds a two-rendition HLS master smoke test | Partial |
| XMLTV / EPG | Native XMLTV import; exact case-insensitive tvg-id matching plus unique normalized channel-name fallback; ambiguous names are not auto-matched; strict tested UTC conversion for signed HHMM offsets and malformed timestamp rejection | Validate live feeds, provider-specific edge cases and guide-to-channel playback on Windows 11 | Partial |
| Online Video / YouTube | Native yt-dlp resolver, separate DASH audio/video URLs passed to libVLC input-slave, resolution caps through 2160p/4K, optional captions, bounded retries/timeouts and cancellation; best-effort CI split-DASH handoff probe added | Validate real DASH audio/video sync, quality changes, playlists, caption timing and upstream extractor failures on Windows 11 | Partial |
| Profile dialogs / login-switch / edit | Native profile selector, create/delete/switch, edit/save display name, avatar and bio | Recreate original profile modal and remaining logout/folder flows; verify persistence across clean restart | Partial |
| Visual effects / transitions | Native appearance setting exists | Compare every original animation, visual effect, hover/click state and reduced-motion behavior | Partial |
| Install / app identity | Native Windows EXE, installer and portable package built in CI | Sign packages, finalize dependency allowlist and complete clean-machine acceptance after licensing clearance | Partial |

## Functional validation matrix

| Area | Automated evidence | Real-device evidence still required |
|---|---|---|
| Qt/C++ build | Windows Release build and all nine registered CTest targets passed in [Master Search run #548](https://github.com/avinashnewdev/Infinity-Player/actions/runs/50604259079); related Home/HLS/audit/DASH runs #535/#539/#540/#541 also passed | Run and operate on a clean Windows 11 x64 PC |
| Code security | CodeQL C++ analysis and findings review passed in run #548 | Review dependency advisories and release SBOM; this is not a full security certification |
| M3U / XMLTV / YouTube / lyrics contracts | Native source-contract checks and dedicated Qt test targets passed in run #548 | Real playlists, provider streams, live EPG, real YouTube DASH and timed lyrics playback |
| HLS / HEVC | Synthetic HLS/AAC, two-language alternate-audio master manifest playback and HEVC software-decode smoke passed in run #539 | Real IPTV streams, audible rendition switching, Main/Main10 samples and output-device playback on target hardware |
| YouTube captions / DASH | Redacted best-effort split-DASH/input-slave smoke passed in run #541 | Real playback, A/V sync, quality switching, long-session drift and caption timing |
| GPU hardware decoding | Build supports automatic/hardware decode request and software-only mode | Record actual decoder path, GPU model, driver, codec profile, bit depth and chroma format |
| Installer | CI built, silently installed, launched and uninstalled the package in runs #535/#539/#540/#541/#548 | Clean Windows 11 acceptance with real playback and no preinstalled developer SDK; signing and licensing remain blocked |
| Portable ZIP | CI extracted and launched the portable package in runs #535/#539/#540/#541/#548 | Test from a non-admin writable path and a clean Windows 11 machine |
| Public package delivery | Installer/portable upload steps were intentionally skipped; no downloadable native Windows binaries were published | Enable only after licensing gate is approved |
| Licensing | Run #540 generated exact runtime paths, versions and SHA-256 values; this PR adds a direct PE import map for VLC plugins/core DLLs | Review PE imports, map each plugin to licence/source, resolve Qt/libVLC/VLC plugin/FFmpeg/yt-dlp/Deno/MSVC obligations and codec patent review |

## Release gates

1. Complete the screen-by-screen UI and interaction parity rows above without changing `main`.
2. Complete real Windows 11 playback acceptance for local files, IPTV/HLS audio, YouTube DASH/captions, equalizer and HEVC software/hardware paths.
3. Complete the exact dependency/plugin allowlist and legal redistribution review. Do not ship the current all-VLC-plugins package under a proprietary licence.
4. Rebuild and retest the minimal approved dependency set; generate a final SHA-256 manifest and notices.
5. Only then enable artifact publication, sign the installer, publish the portable ZIP and create a release.

**Current decision: NOT RELEASE-READY.** The integrated native branch now includes responsive Home/Audio/Video artwork views, Master Search pills with active-profile saved-playlist search, alternate-audio HLS manifest coverage, a redacted split-DASH/input-slave smoke and the nine-target CTest suite. Latest Search run #548 and related Home/HLS/audit/DASH runs #535/#539/#540/#541 passed build, tests, CodeQL, feature contracts and package smoke checks. CI still does not prove real IPTV provider audio, audible track switching, real YouTube A/V sync/caption timing, Bluetooth/USB output, GPU HEVC decode, clean Windows 11 acceptance, signing or legal/patent clearance. Public binary uploads remain disabled.
