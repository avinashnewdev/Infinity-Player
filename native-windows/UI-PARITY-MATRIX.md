# Infinity Player — Original UI to Native Windows parity matrix

A report updated against native branch commit `02b17628d16bf42ac79c55ec9c01a293b8598451` (2026-12-14); later commits may add fixes.
Reference UI: `main/index.html` at `0fb9e6cfbe94491c392e46f007af3f71610d33a7`.
This is an engineering gap list, not a completion claim. The original web/PWA branch is read-only for this work.

## Screen-by-screen comparison

| Original screen / workflow | Native implementation found | Remaining parity work | Status |
|---|---|---|---|
| Home / greeting / moods / recently-added / recently-played / playlist cards | Native Home welcome, Library/History/Favourites counts, recent lists with bounded local and embedded artwork, named Audio/Video saved-playlist list, nine mood-to-EQ shortcuts, randomized Daily Mix and persisted Continue Listening/Watching tile | Add original rich hero treatment and responsive visual parity | Partial |
| Master Search | Native source-scoped search across Library/Recently played/Favourites, Audio/Video filters, A–Z/Z–A sort, case-insensitive title/full-path match, deduplication, result count and empty state | Match original chip styling, grouped result sections and loading states | Partial |
| Audio | Native audio list with folder selector, All folders/Online streams groups, A–Z/Z–A sorting, local artwork thumbnails and Import folder action backed by cancellable indexing | Match original artist/album browsing, cover cards and full playlist actions | Partial |
| Video | Native video list with folder selector, All folders/Online streams groups, A–Z/Z–A sorting, local artwork thumbnails and Import folder action backed by cancellable indexing | Match original poster/artwork cards and richer video browsing/playback actions | Partial |
| Now Playing / full player | Native libVLC video surface, playback bar, track selection, fullscreen and mini-player | Match original player layout, artwork/lyrics states, overlay controls, gestures, fit/fill/stretch, PiP and all menu states | Partial |
| Queue / playlists | Native playlist dock, M3U import/export, reorder, repeat, next/previous, shuffle, profile-scoped named Audio/Video playlists and dedicated Playlists navigation page with type/search/load/save/rename/delete/M3U8 export | Match original playlist-card artwork, cover editing and full queue interaction parity | Partial |
| Lyrics | Native same-name LRC display | Add original lyric browsing/fetch workflows and broader formats; verify synchronized display and empty/error states | Partial |
| Equalizer / Audio output | Native 10-band libVLC equalizer, persistent preamp and sliders, bounded custom preset save/load/delete, audio output device enumeration/selection and persisted preference | Match bypass and test signal; validate Bluetooth/USB/system-default routing with physical audio output | Partial |
| Settings — General & Appearance | Native appearance, glass surface, accent and visual-effects settings | Match all original general controls, wallpaper/custom background, animations, transitions and persisted settings | Partial |
| Settings — Music | Native Music Settings page with 7 EQ presets (Flat, Bass Boost, Vocal, Rock, Pop, Classical, Night Mode), Custom mode and session sleep timer | Match all original music controls; add custom preset save/delete, preamp and verify supported behavior for crossfade/pitch controls before exposing them | Partial |
| Settings — Profile & Folders | Native create/switch/delete profile dialog, profile-isolated library/history/favourites/playlists and Continue resume state, one-time legacy resume migration to Default, validated 512px avatar PNG, editable display name and bio; avatar/metadata shown in profile selector and list | Match original profile modal, folder management and complete profile settings parity | Partial |
| IPTV / M3U / M3U8 | Native local/remote M3U import, export, channel metadata, named playlists and capped HLS reconnect backoff | Match original IPTV management UI; validate provider audio, alternate renditions, subtitles, reconnect recovery and channel artwork on Windows 11 | Partial |
| XMLTV / EPG | Native XMLTV import; exact case-insensitive tvg-id matching plus unique normalized channel-name fallback; ambiguous names are not auto-matched | Validate live feeds, time-zone edge cases, malformed-feed handling and guide-to-channel playback on Windows 11 | Partial |
| Online Video / YouTube | Native yt-dlp resolver, separate DASH audio/video URLs, resolution caps through 2160p/4K, optional captions, bounded retries/timeouts and cancellation when another media item is selected | Validate separate DASH audio/video, sync, quality changes, playlists, captions and upstream extractor failures on Windows 11 | Partial |
| Profile dialogs / login-switch / edit | Native profile selector, create/delete/switch, edit/save display name, avatar and bio | Recreate original profile modal and remaining logout/folder flows; verify persistence across clean restart | Partial |
| Visual effects / transitions | Native appearance setting exists | Compare every original animation, visual effect, hover/click state and reduced-motion behavior | Partial |
| Install / app identity | Native Windows EXE, installer and portable package built in CI | Sign packages, finalize dependency allowlist and complete clean-machine acceptance after licensing clearance | Partial |

## Functional validation matrix

| Area | Automated evidence | Real-device evidence still required |
|---|---|---|
| Qt/C++ build | Windows Release build passed in Actions run [#341](https://github.com/avinashnewdev/Infinity-Player/actions/runs/49079251486) | Run and operate on a clean Windows 11 x64 PC |
| Code security | CodeQL C++ analysis and review steps passed in run #403 | Review dependency advisories and release SBOM; this is not a full security certification |
| M3U / XMLTV / YouTube / LRC contracts | Existing checks passed in run #403; this change adds cancellation, bounded timeout/retry and 4K cap contracts | Real playlists, provider streams, live EPG and real YouTube DASH playback |
| HLS / HEVC | Synthetic HLS/AAC and HEVC software decode smoke tests passed in run #403 | Real IPTV streams, alternate audio renditions, Main/Main10 samples and audio output on target hardware |
| YouTube captions / DASH | Resolver smoke step passed in run #403; source contracts now cover separate streams, retries, cancellation, 60-second timeout and 2160p caps | Real playback, audio/video synchronization, resolution switching and caption timing |
| GPU hardware decoding | Build supports automatic/hardware decode request and software-only mode | Record actual decoder path, GPU model, driver, codec profile, bit depth and chroma format |
| Installer | CI silently installed, launched and uninstalled package in run #403 | Clean Windows 11 acceptance with real playback and no preinstalled developer SDK |
| Portable ZIP | CI extracted and launched package in run #403 | Test from non-admin writable path and a clean Windows 11 machine |
| Public package delivery | Upload steps were intentionally skipped; no artifacts were uploaded by run #403 | Enable only after licensing gate is approved |
| Licensing | Notices and dependency inventory generated | Resolve Qt/libVLC/VLC plugins/FFmpeg/yt-dlp/Deno/MSVC redistribution obligations and codec patent review |

## Release gates

1. Complete the screen-by-screen UI and interaction parity rows above without changing `main`.
2. Complete real Windows 11 playback acceptance for local files, IPTV/HLS audio, YouTube DASH/captions, equalizer and HEVC software/hardware paths.
3. Complete the exact dependency/plugin allowlist and legal redistribution review. Do not ship the current all-VLC-plugins package under a proprietary licence.
4. Rebuild and retest the minimal approved dependency set; generate a final SHA-256 manifest and notices.
5. Only then enable artifact publication, sign the installer, publish the portable ZIP and create a release.

**Current decision: NOT RELEASE-READY.** Run #403 (profile-name hardening PR validation) passed the Qt/MSVC Release build, native data-store regression tests, CodeQL analysis, synthetic HLS/AAC and HEVC software-decoding smoke tests, and installer/portable extraction plus GUI-startup checks. Artifact uploads were intentionally skipped. It does not prove original UI parity, real IPTV/YouTube playback, audible audio output, GPU hardware decoding, clean Windows 11 device acceptance or licensing clearance.
