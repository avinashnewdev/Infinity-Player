# Native Windows media test matrix

This matrix separates automated build checks from real playback checks. A green compile does not prove a stream has audible audio or that the GPU decoder is active.

## Home UI parity checks

| Test ID | Action | Pass condition | State |
|---|---|---|---|
| HOME-00 | Open Home at different local times; open with saved playlists in two profiles; select a playlist chip, Create Playlist and each mood chip | Good morning/afternoon/evening follows local time; active profile's Audio/Video playlists, Create Playlist and mood-to-EQ shortcuts appear in the same horizontal rail; one click loads only the selected profile/type, opens playlist creation or applies the expected preset/sleep timer | Source implementation and feature contract added; Windows 11 visual/persistence acceptance pending |
| HOME-01 | Add several local audio tracks with sidecar cover art; mark some as favourites and play some tracks; reopen Home | Daily Mix artwork shows up to four distinct local covers, prioritizes Most Played then Favourites then History then Library, skips duplicates and shows a neutral music glyph when artwork is absent | Source implementation and feature contract added; Windows 11 visual acceptance pending |
| HOME-02 | Save a resume position for a local audio/video file with sidecar artwork and reopen Home; repeat with missing artwork | Continue card shows the saved media title, position/duration and proportional progress bar, displays bounded local cover artwork when available, and shows a neutral play fallback otherwise; clicking Continue reopens media at the saved position | Source contract added; Windows 11 playback/visual acceptance pending |
| HOME-03 | Add/remove library media and refresh Home repeatedly | Mosaic updates from current profile data, remains clipped inside the Daily Mix card, and shares the eight-image decode budget with other Home rails | Windows 11 interaction and visual acceptance pending |
| HOME-04 | Resize the Home page across narrow and wide window sizes and compare with the original HTML Home | Cards and artwork remain legible without horizontal clipping; no extra Library/History/Favourites stats row appears; exact original saved-playlist/mood chip placement and aurora/hover effects are recorded as parity gaps until matched | Not run on target PC |
| HOME-05 | Open Home with multiple profile-scoped saved playlists; use the new playlist cards; import a file and a folder | Recently Added and Recently Played appear vertically in the original section order; Import actions open file/folder selection or play all audio; playlist chips show Audio/Video type icons and track counts and load the selected profile playlist on single-click | Source contracts added; Windows 11 interaction acceptance pending |


## Embedded artwork checks

| Test ID | Action | Pass condition | State |
|---|---|---|---|
| ARTWORK-01 | Add MP3 with ID3 APIC, FLAC with PICTURE and M4A/MP4 with covr artwork; include one file without a cover | ID3, FLAC and MP4 covers are extracted within the 8 MiB encoded-image limit, decoded within the image-edge/pixel limits, and shown on their cards; missing/invalid art uses the neutral fallback | Parser regression tests added; Windows 11 visual acceptance pending |

## Automated CI

| Check | Expected result | Current proof |
|---|---|---|
| Qt/MSVC configure and compile | Release executable produced | GitHub Actions workflow |
| C++ static security analysis | CodeQL security-extended query suite completes; SARIF findings printed; high/critical block release | CodeQL init/analyze and SARIF review steps |
| Qt runtime deployment | Required Qt DLLs and platform plugins deployed | windeployqt step |
| VLC runtime deployment | libVLC DLLs and VLC plugins copied | Workflow step |
| YouTube resolver | yt-dlp SHA-256/version and Deno SHA-256/version verified; helper starts with Deno runtime | Workflow step |
| Per-track play counts | Actual Playing event increments the active profile's bounded play-count store; Most Played ranking is persisted and included in profile backup/restore | LibraryStore regression tests and feature contracts |
| Windows GUI subsystem | Application launches without a console window | CMake target property; verify on Windows 11 |
| Portable package | ZIP contains `Launch-InfinityPlayer.cmd` and signed VC++ prerequisite | Compress-Archive step |
| Installer package | Inno Setup EXE created with Microsoft-signed VC++ prerequisite | ISCC.exe step |
| VC++ runtime prerequisite | Authenticode signature verified; installer installs it when absent; registry confirms x64 runtime | Download/signature validation and silent installer smoke test |
| x64-compatible installer mode | Restricts install to x64-compatible systems and enables 64-bit install mode | Source contract added; Windows 11 ARM64 x64 emulation not manually tested |

## Native music settings checks

| Test ID | Action | Pass condition | State |
|---|---|---|---|
| MUSIC-01 | Select each built-in equalizer preset | Ten bands update, values persist, playback EQ is enabled | Automated build passed; manual audio check pending |
| MUSIC-02 | Select Custom | Existing user bands remain unchanged and are not overwritten by a preset | Not run on target PC |
| MUSIC-03 | Set 15/30/60/90 minute sleep timer | Timer stops active playback at the selected time; Off cancels it | Not run on target PC |
| MUSIC-04 | Change Sub-Bass Boost from 0 to 6 and 12 dB while playing a known audio file | The 60 Hz equalizer band changes by the requested boost, preference persists after restart and playback remains free of obvious clipping | Native EQ wiring/source contract added; listening test pending |
| MUSIC-05 | Toggle Preserve Pitch, restart, then test 0.5x, 1x and 2x on speech/music | VLC time-stretch option is created from saved preference; vocal pitch remains stable when enabled; preference persists | Native startup option/source contract added; listening test pending |

## Settings and profile UI parity checks
| Test ID | Action | Pass condition | State |
|---|---|---|---|
| SETTINGS-UI-01 | Open Settings → General & Appearance; change theme, glass and accent preset; choose a custom accent colour and custom background colour | Each selection applies immediately; custom accent/background remain after app restart; choosing an accent preset clears the custom accent override | Automated source contracts added; Windows 11 visual/persistence check pending |
| SETTINGS-UI-03 | Choose a wallpaper image; test a supported image and an oversized image; then choose Reset background | Supported images are stored as absolute local paths and shown behind native pages; files over 20 MB, dimensions over 8192 px or over 20 MP are rejected; Reset clears custom colour and image | Automated source contract added; Windows 11 visual check pending |
| SETTINGS-UI-04 | Choose primary/companion accent and primary/surface background colours; restart and reset | All four colours apply and persist independently; preset accent clears custom accent overrides; Reset background clears both custom background colours and wallpaper | Source contracts added; Windows 11 visual/contrast check pending |
| SETTINGS-UI-05 | Switch Motion & Wave Animation Full/Subtle/Off and UI Click Sound On/Off | Wave progress and page transitions follow the selected motion level; Off stops animation; click feedback follows the sound toggle | Source contracts added; Windows 11 interaction check pending |
| SETTINGS-UI-06 | Move Quick Hue Harmony sliders for accent and background, then choose manual colour overrides | Accent pair and background gradient update independently and persist after restart; manual picker choices continue to work | Source contracts added; Windows 11 visual/contrast check pending |
| PRIVACY-01 | Turn Remember recent media off/on and clear profile activity | Off suppresses new history writes; Clear removes history, play counts and favourites only, leaving Library registration and original media intact | LibraryStore regression and source contracts added; Windows 11 UI check pending |
| HOME-UI-01 | Start Infinity Player with an existing profile and no media playing | Native app opens the Home page by default, matching the original player; Now Playing remains available from navigation | Automated source contract added; Windows 11 visual check pending |
| SETTINGS-UI-02 | Select Settings, then Music Settings from the left navigation; then open IPTV and Online Video | Settings shows the expected General or Music tab; navigation page mappings still open IPTV and Online Video without off-by-one routing | Automated source contract added; Windows 11 navigation check pending |
| PROFILE-UI-01 | Open Settings → Profile & Folders; inspect active profile, edit/switch profile, open profile backup manager | Active display name/bio follows the selected local profile; manager and backup actions open the existing safe workflows | Automated source contract added; Windows 11 check pending |
| PROFILE-UI-03 | Open Profiles, select different profiles, inspect avatar and bio tooltips, then open Edit profile | The profile manager is a modal themed dialog; avatar rows have consistent dimensions, selection is visible, Create/Use/Delete actions are distinct, editor styling matches the native theme and Save/Cancel remain usable at 100–150% display scaling | Named dialog styling and feature contract added; Windows 11 visual/accessibility acceptance pending |
| PROFILE-UI-02 | From Profile & Folders open Manage Library folders and Add folder & scan | Folder registrations are profile-scoped; Rescan and Forget behavior remains non-destructive to source media | Existing folder store contracts plus new UI wiring contract; Windows 11 check pending |
| PLAYER-UI-01 | On the video surface, swipe horizontally/vertically, scroll the wheel and double-click; use Ctrl+Up/Down, M, E and G | Horizontal swipe seeks; left vertical swipe adjusts brightness; right vertical swipe adjusts volume; wheel changes volume; double-click toggles fullscreen; HUD reports changes; keyboard shortcuts work outside text fields | Native source contracts added; Windows 11 gesture acceptance pending |
| PLAYER-UI-02 | Use main and mini-player Previous/Next and -10s/+10s; adjust volume from either player surface and close/reopen the mini-player | Queue navigation and bounded seek work; main/mini volume sliders remain synchronized; closing mini-player removes its slider registration without stale references | Native source contracts added; Windows 11 transport acceptance pending |
| VIDEO-EDGE-01 | Open 4-Side Stretch and adjust each edge separately from -50.0% to +100.0%, then restart and reset | The clipped native viewport independently scales/translates the video surface; all edge values and zoom persist; Reset restores all values to defaults and keeps the zoom slider synchronized | Native geometry/source contracts added; visual clipping and playback acceptance pending |
| VIDEO-EDGE-02 | Run the VideoViewportTransformTests CTest target | Pure transform tests cover default fit, 2x zoom, independent left and right edge scaling, vertical edge scaling, clamping and empty viewport bounds | Passed 1/1 in Windows CI run #50985419200; final PR-head revalidation pending |
| VIDEO-FIT-01 | Test Fit, Fill and Stretch on 4:3 and 16:9 sources, resize/fullscreen and restart | Fit preserves source/manual aspect and crop; Fill crops to the viewport aspect; Stretch forces the viewport aspect without crop; mode persists and manual Aspect/Crop settings are restored when returning to Fit | Native control, resize reapply and normalized aspect helper implemented; Windows 11 playback acceptance pending |

## Manual Windows 11 playback matrix
| WIN11-REPORT-01 | Generate Windows 11 acceptance report | Run `Invoke-Windows11Acceptance.ps1` on the target Windows 11 PC | Report captures OS/GPU/audio inventory, prompts through the manual test list, redacts URLs/token-like notes and marks skipped/failed checks accurately | Script and source contracts added; target-PC run pending |


Run `powershell -NoProfile -ExecutionPolicy Bypass -File native-windows/scripts/Invoke-Windows11Acceptance.ps1` on the target PC to capture OS/GPU/audio inventory and a JSON pass/fail/skip report. The report is a manual acceptance aid; it does not replace actual listening or decoder-path verification.

Record Windows build, GPU model, driver version, VLC plugin set, provider (do not include signed stream URLs), result, audible output, selected audio track, decoder path and logs.

| Test ID | Media | Path to test | Pass condition | State |
|---|---|---|---|---|
| HOME-14 | Home mood shortcuts and Daily Mix | Tap each mood, build Daily Mix with audio, video, favourites, recently played and most-played tracks in library | Mood applies mapped EQ preset; Sleep starts 30-minute timer; Daily Mix prioritizes genuine play-count ranking, then favourites/recent/Library, includes only audio, deduplicates items and randomizes order | LibraryStore/source contracts added; manual UI validation pending |
| HOME-16 | Home artwork sidecars | Open local audio/video with same-name image or cover/folder.jpg | Recent Added/Played and saved playlist cards show a scaled thumbnail; files over 8 MB and images over 20 MP are skipped; no more than eight thumbnails are decoded per refresh | Source contract added; manual Windows 11 visual check pending |
| HOME-17 | Most Played rail and profile playback counts | Successfully play two audio tracks different numbers of times, switch profile, export/import profile backup | Play counts increment only after libVLC reports Playing, ranking sorts by count/recency, profile data stays isolated and backup/restore preserves counts; Home shows the top three available audio tracks | LibraryStore regression and source contracts added; manual Windows 11 UI/playback validation pending |
| HOME-18 | New Playlist and Add files | Create an empty Audio and Video playlist, then add matching local media files from Home/Saved Playlists | Empty playlist is persisted and visible with 0 tracks; Add files appends unique compatible entries; duplicate files are skipped and data remains profile-scoped | LibraryStore regression/source contracts added; manual UI acceptance pending |
| HOME-19 | Play All Audio | Add mixed audio/video items to Library and activate Play All Audio | Queue includes every unique supported audio item from the active profile, excludes video, starts the first track and preserves queue order | Source contract added; manual Windows 11 playback acceptance pending |
| RESUME-15 | Continue Listening / Watching | Play local file or direct HTTP(S) media for 10+ seconds, close app, relaunch | Home shows last title/progress; Continue reopens media and seeks only after duration is available; selected saved target is not overwritten by current playback; missing files and completed items are hidden | Source contract added; manual Windows 11 validation pending |
| FOLDERS-01 | Profile-scoped library folders | Add & scan a folder, switch profiles, rescan and forget the folder registration | Saved folder roots stay isolated by profile; rescan indexes media with the existing 10,000-file cap and cancellation; Forget never deletes media files or existing Library records | Automated source contract added; manual Windows 11 UI validation pending 
| FOLDERS-02 | Profile folder backup | Export a profile with saved folder roots, import it under a new profile name, then delete the restored profile | Backup restores only absolute folder paths; it never scans or copies media; deleting the profile removes its saved folder-root settings | LibraryStore regression test added |
| LYRICS-01 | Manual synchronized LRC selection | On Now Playing choose Load lyrics for a local or online item; test UTF-8 BOM, multiple timestamps on one line, empty and oversized files | External .lrc is read as UTF-8 under 2 MB, timestamps are sorted and lyrics follow playback position; a missing/unreadable file shows a useful state | Source contract added; manual Windows 11 UI/playback check pending |
| LYRICS-02 | Synchronized SRT/WebVTT lyrics | Load same-name or manual `.srt`/`.vtt` file during playback; test multi-line cues, hour/no-hour timestamps and markup | Cue start times are sorted and displayed in sync; VTT cue tags/entities are handled without loading a subtitle track | LyricsParser Qt regression target added; manual Windows 11 playback check pending |
| LYRICS-03 | Plain text lyrics | Load `.txt` lyrics for local or online media | UTF-8 text is displayed as static lyrics without fake timestamps; empty and oversized files show a clear state | Source contract added; manual UI check pending |
| LYRICS-04 | Online LRCLIB search and fetch | During playback choose Find online, search by title/artist, select a result and load it; test no-match, instrumental, offline, rate-limit, redirect, fractional ID and oversized numeric ID cases | HTTPS-only LRCLIB v1 search/get; fixed `lrclib.net` origin with HTTP, lookalike-host, user-info and non-standard-port rejection; automatic redirects disabled; User-Agent, 15-second timeout, 2 MB cap, strict JSON/status checks, exact-safe-integer record IDs and Retry-After messaging; synchronized LRC preferred with static-text fallback; track-change guard | OnlineLyricsClient Qt regression tests cover origin, request policy, malformed IDs and payload limits; real provider response/playback synchronization on Windows 11 pending |
| APP-01 | GUI startup | Launch from Windows Explorer | Application opens without a console window; closing a separate terminal does not terminate it | Not run on target PC |
| APP-02 | Fullscreen auto-hide | Enter fullscreen, leave cursor idle 5 seconds, then move it | Controls and cursor hide; moving mouse reveals controls; Esc exits fullscreen | Not run on target PC |
| UI-01 | Video surface binding | Open a local video and a direct HTTP(S) stream | libVLC binds to the native HWND before playback; video appears in the player surface | Not run on target PC |
| UI-05 | Home and Audio/Video visual cards | Open Home with at least 10 library items, then Audio Library and Video Library; resize the window and scroll | Home scrolls vertically with Daily Mix/Continue feature cards and a Most Played audio rail, Recently Added is a horizontal artwork rail, Audio uses square-ish cover cards, Video uses 16:9 poster cards, filenames stay readable, missing art shows a safe fallback icon, double-click still opens media | Source contract added; Windows 11 visual acceptance pending |
| UI-02 | Persistent playback bar | Navigate Home, Library, IPTV and Online Video while media plays | Play/pause/stop/seek/volume/title remain available on every page | Not run on target PC |
| UI-03 | Mini Player | Start local video, open Mini Player, resize main window, close mini window | Video stays in mini window, transport works, video returns to main surface after close | Not run on target PC |
| UI-04 | Fullscreen control auto-hide | Enter fullscreen, move pointer to reveal controls, then leave idle for five seconds; move pointer again and press Escape | Controls and cursor hide after five seconds, mouse movement restores them, and Escape exits fullscreen | Source implementation present; manual Windows 11 timing/UI validation pending |
| EPG-01 | XMLTV guide | Import valid XMLTV file with UTC and offset timestamps | Current/upcoming programme list appears in local time; exact case-insensitive tvg-id matches take priority; a unique normalized display-name fallback matches when IDs differ; duplicate channel names remain unmatched; search filters channel/title | Qt unit tests added; live-feed test pending |
| EPG-02 | XMLTV timezone parsing | Import XMLTV timestamps without offset, with +0530 and -0400 offsets, invalid calendar dates, out-of-range offsets and trailing data | All valid times are converted to UTC before comparison and displayed in local time; malformed timestamps are ignored | XmltvTimeParser Qt regression target added; real provider feed and Windows 11 timezone display pending |
| EPG-03 | Remote XMLTV feed import | Enter an HTTP(S) XMLTV URL and choose Import / Refresh; test HTTP errors, redirects, timeout, empty/malformed XML and oversized feeds | Only HTTP(S) URLs without embedded credentials/fragments are accepted; a hard 20-second deadline, 25 MB cap and five-redirect maximum apply; HTTPS cannot downgrade; final URL is revalidated; external DTDs are not fetched and entity expansion is bounded | XmltvFeedParser Qt regression target and source contracts added; provider feed acceptance on Windows 11 pending |
| DIAG-01 | Playback diagnostics | Open Settings → Open playback diagnostics log with local libVLC warnings present | Local warning/error log opens; query values, URL user-info, Bearer credentials and common API/session secrets are already redacted on disk | Automated redactor regression added; Windows 11 log-open check pending |
| HLS-01 | HLS VOD with AAC audio | HTTP(S) M3U8 | Stable video and audible audio, no repeated buffering | Not run on target PC |
| HLS-02 | HLS live with alternate audio renditions | HTTP(S) M3U8 | Track list refreshes when ES tracks appear; each selectable track produces audio | Synthetic two-rendition HLS master manifest and VLC playback smoke test added to CI; audible switching on Windows 11 pending | 
| HLS-03 | HLS master playlist with two audio languages | Local synthetic CI master, then a provider master playlist on Windows 11 | Master manifest exposes both audio renditions; native track selector lists both and switching to each produces audible output without video interruption | CI manifest/playback smoke pending; physical Windows 11 switching pending |
| IPTV-03 | M3U playlist with EXTINF and relative URLs | Local and hosted M3U | Channel names/groups/logos retained; relative URLs resolve; double-click plays | Not run on target PC |
| PLAYLIST-02 | Shuffle mode | Toggle Shuffle and restart app | Shuffle setting persists; Next and end-of-track choose a different random item when at least two entries exist | Automated source contract; manual playback pending |
| PLAYLIST-03 | Named Audio/Video playlists | Save current queue, load, rename and delete named playlists | Collections remain isolated by profile and type; Home quick access loads a saved queue | Qt storage CRUD tests and source contracts added; UI validation pending |
| PLAYLIST-13 | Saved Audio/Video playlists | Create, rename, load, delete and switch active profile | Audio and Video playlist namespaces persist independently (same name is allowed across types); metadata and current queue restore per profile; duplicate/unsafe names within each type are rejected | Qt regression tests passed in Run #448; manual UI validation pending |
| PLAYLIST-16 | Dedicated Playlists page | Switch Audio/Video, search, load, save queue, rename and delete | Page list refreshes on type/search/profile changes; selected queue loads in Now Playing; invalid/duplicate names are rejected | Source contract added; manual Windows 11 validation pending |
| PLAYLIST-17 | Export a saved playlist | Select Audio/Video playlist and export M3U8; re-import the file | URL, title, group, logo and tvg-id metadata are preserved; CR/LF injection is stripped; current queue remains unchanged | Source contract added; manual Windows 11 round-trip pending |
| PLAYLIST-18 | Replace an existing named playlist | Save a new queue using the same name with different letter case | App asks for confirmation, preserves the existing display name and replaces only the selected Audio/Video collection | Qt regression + source contract added; manual UI validation pending |
| IPTV-04 | HLS master playlist | HTTP(S) M3U8 | Master manifest is treated as one stream; playback selects a rendition | Not run on target PC |
| IPTV-05 | Remote M3U URL import | HTTP(S) M3U | Network request completes, channels appear in visible playlist dock, selected channel plays in Now Playing | Not run on target PC |
| IPTV-06 | Remote playlist logo URL | HTTP(S) M3U | Remote `file://` and non-HTTP(S) logo references are rejected; downloads abort above 256 KB and max 40 requests | Not run on target PC |
| IPTV-10 | Remote playlist logo image dimensions | Hosted M3U with a compressed logo image reporting dimensions above 8192 px or 20 MP | Logo is rejected before full-size pixmap decoding; normal-sized logos scale to 64×44 without changing playback | Automated source contract added; manual Windows 11 visual check pending |
| IPTV-11 | Redirected remote M3U base URL | Hosted M3U URL redirects to a different path and uses relative channel links | Relative channel URLs resolve against the final validated HTTP(S) response URL, not the original URL | Automated source contract added; manual Windows 11 redirect test pending |
| IPTV-07 | Playlist size guard | Local or remote M3U file/URL | Import aborts above 20 MB and caps entries at 10,000 | Automated code path; target stress test pending |
| IPTV-08 | HLS reconnect recovery | Interrupt a network HLS stream and restore network during retry window; also press Stop during the retry delay | Up to 3 retries at 2/4/8-second backoff; manual Stop suppresses late errors/retries; opening new media resets retry budget | Automated source contract added; manual Windows 11 test pending |
| IPTV-09 | Initial HLS URL open failure | Open a malformed/unreachable HTTP(S) M3U8 while another stream was previously selected | Previous media URL is not retried; user receives one clear open error; a new Play action starts a fresh retry budget | Source contract added; manual Windows 11 validation pending |
| YT-06 | Public YouTube video | Standard watch URL and youtu.be URL at Best/360p/480p/720p/1080p/1440p/2160p caps | Resolver returns separate DASH video/audio URLs where available (or a compatible muxed fallback); audio stays synchronized and selected height cap is respected | Not run on target PC |
| YT-07 | YouTube playlist URL | Playlist URL | Playlist entries are enumerated, visible in Now Playing and individually playable | Not run on target PC |
| YT-08 | YouTube captions | Public video with English/Hindi captions | Caption-only VTT download completes within the extraction timeout, captions appear, video file is not downloaded by subtitle process | Not run on target PC |
| CC-01 | Streaming CC control | Play a YouTube video with captions, then an IPTV stream with embedded subtitles; also open a local file | One CC toggle fetches/turns YouTube captions on/off, selects/turns embedded IPTV caption tracks on/off, disables for local media, and remains separate from manual offline subtitle loading | Source contracts added; Windows 11 caption/audio validation pending |
| YT-09 | Resolver cancellation | Start YouTube extraction, then immediately open a local file or IPTV URL | The manually selected media starts and the stale resolver cannot replace it | Not run on target PC |
| YT-10 | Resolver timeout | Use a deliberately unavailable or stalled network connection | Single-video, playlist and caption child processes terminate at the 60-second hard limit and the UI reports failure | Not run on target PC |
| YT-11 | Separate DASH video/audio handoff | Public unrestricted YouTube sample in CI and on Windows 11 | Resolver returns two valid HTTP(S) URLs; libVLC opens video with audio input-slave; signed URLs and verbose logs are never printed; real sync/caption timing is checked separately | Best-effort redacted CI probe added; physical Windows 11 A/V sync acceptance pending |
| SUB-05 | External SRT/VTT and embedded subtitles | Local file | Subtitle appears and can be turned off | Not run on target PC |
| HEVC-SW-06 | HEVC Main 8-bit and Main10 10-bit samples | CI generates both profiles, verifies Main10 `yuv420p10le` with ffprobe and forces VLC software decode | Synthetic Main and Main10 samples decode in CI; record CPU use and actual decoder for known-good Windows 11 files | CI smoke added; target PC playback pending |
| DECODER-01 | Settings → Video Decoder | Set H.264 and H.265 independently to Automatic, then set either one to Software only; restart the app and reopen a local sample encoded with each codec | Preferences persist into the libVLC instance at startup; Automatic allows GPU decode when supported; a Software-only choice applies software decoding to both codecs because libVLC 3 has a shared HW switch; status explains the restart requirement and effective policy | Source contracts added; target-GPU playback confirmation pending |
| HEVC-GPU-07 | Same HEVC sample | Hardware decode any | On an HEVC-capable GPU, confirm VLC/libavcodec hardware decoder and Windows GPU Video Decode activity; on NVIDIA GT 710 (GK208/Kepler), HEVC hardware decode is unsupported and software fallback is the expected result | GT 710 hardware HEVC unsupported; another compatible GPU required for HEVC hardware acceptance |
| AUDIO-08 | MP3/FLAC/WAV local | Local file | Audible output, seek, EQ and spectrum checked | Not run on target PC |
| EQ-04 | Custom EQ presets | Save, load, overwrite and delete a custom preset | All 10 bands and preamp round-trip through QSettings; maximum of 32 presets | Source contract added; manual UI validation pending |
| LIB-11 | Recursive folder scan | Local folder tree | Supported media files are indexed once (max 10,000) without duplicate entries; library persists after restart | Not run on target PC |
| PROFILE-12 | Profile backup migration | Export profile, import under new name | Library, history, favourites and playlist restore; duplicate name, unsafe names, invalid JSON and live-store overwrite are rejected; avatar and text metadata are restored | Qt regression test passed in Run #448; manual UI validation pending |
| PROFILE-13 | Profile name safety and casing | Create/switch/import/delete profiles using case variants and invalid names | Reject empty, over-64-character, slash-containing and control-character names; treat profile identity case-insensitively; protect Default; allow deleting legacy invalid names created by older builds | Qt regression tests and feature contracts passed in Run #448; Windows UI validation pending |
| INSTALL-09 | Clean Windows 11 x64 VM/PC | Installer | Install, launch, play local sample, uninstall cleanly | Not run on target PC |
| PORTABLE-10 | Clean Windows 11 x64 VM/PC | Portable ZIP | Extract to non-admin folder, launch, play local sample | Not run on target PC |

## Native YouTube troubleshooting capture\n\n1. Use a public, unrestricted YouTube video first.\n2. Confirm the package contains `yt-dlp.exe`, `yt-dlp-LICENSE.txt` and `yt-dlp-THIRD_PARTY-LICENSES.txt`.\n3. Check the visible extraction error for private, age-restricted, region-blocked or unavailable videos.\n4. YouTube playlist import is implemented; account/cookie flows are not yet implemented. Do not mark playlist playback as passed until tested on Windows 11.\n\n## HLS audio troubleshooting capture

1. Use a non-secret public test stream first. Never commit private IPTV credentials or signed URLs.
2. Confirm the URL opens on the target PC and that the same stream has audio in VLC desktop.
3. Check the stream's audio codec and audio rendition/group in its HLS manifest.
4. Wait for the stream's audio elementary stream (ES) event; the native app refreshes track menus when libVLC reports ES add/delete events.
5. Record the selected track, Windows output device, volume, mute state and libVLC error message.
6. If audio is still absent, capture libVLC verbose logs and compare the same URL with the exact VLC 3.0.24 package. Do not claim fixed based on video-only playback.

## HEVC decoder verification

The app requests --avcodec-hw=any; that is a preference, not proof of GPU decoding. Confirm the active decoder from VLC/libavcodec logs and Windows GPU Video Decode engine. Test a known-good HEVC sample in both software and hardware modes and record the actual result. Hardware capability depends on GPU model, driver, profile, bit depth, chroma format and resolution. NVIDIA's decoder capability table lists HEVC as unsupported on Kepler; the user's GT 710 is a GK208/Kepler-class board. On this hardware the correct target is stable software decoding, not a GPU-decoder pass. Use a separate HEVC-capable GPU to validate hardware decoding.

## Latest automated evidence

GitHub Actions [Native Windows CI #716](https://github.com/avinashnewdev/Infinity-Player/actions/runs/51067717937), run on 2026-12-22 for base commit `0ff18c1ba2874164048ecc90a4e0d3254f77bc13`, passed the Release build, all 12 CTest targets, CodeQL C++ analysis and findings review, native feature contracts, Windows GUI verification, Qt/VLC deployment, HLS/AAC with a two-rendition alternate-audio manifest, HEVC Main and Main10 software decoding, dependency manifest and PE import map, portable ZIP extraction/launch and installer install/launch/uninstall. No CI step failed.

The non-binary audit artifact is `InfinityPlayer-Dependency-Licensing-Audit` (ID `17552665751`, SHA-256 `fe11372507715cded335f45b1ab1fbfe3fe3fb55f17a92fb79dfc7db1a925d91`). It still reports 360 VLC plugin DLLs, 1,600 direct imports and zero unresolved direct imports; those figures do not establish licence clearance or full transitive dependency resolution.

Signing was skipped (no certificate configured) and binary uploads were skipped by the release gate. The workflow used Windows Server 2022, not a physical Windows 11 target.

## What CI cannot prove

GitHub-hosted Windows runners do not represent the user's GPU, audio device, IPTV provider or clean machine. Real HLS audio, hardware HEVC, and installation acceptance remain pending until tested on a Windows 11 device.


## Profile state and avatar safety checks

| Test ID | Action | Pass condition | State |
|---|---|---|---|
| PROFILE-14 | Save a playback position in Default, switch to a second profile | Continue Listening/Watching shows only the second profile's position; Default's position remains intact | Qt unit tests cover unique keys and profile isolation; manual UI check pending |
| PROFILE-15 | Launch an older install with a legacy shared resume position | Existing resume data migrates into Default once and does not appear in another profile; existing Default data is not overwritten | Qt unit tests cover migration and existing-value protection; manual migration UI check pending |
| PROFILE-16 | Save an avatar below the limits, then test a corrupt/oversized image | Valid images are stored as bounded 512px PNG; invalid/oversized files are rejected without replacing the existing avatar | Qt unit tests added; manual UI check pending |
| PROFILE-17 | Enter a bio longer than 2048 characters | Save is rejected and existing profile metadata remains unchanged | Automated source contract added; manual UI check pending |

| PROFILE-18 | Switch profiles while media continues playing | Current media keeps its original profile resume record and does not replace the new profile's Continue tile | Automated source contract added; manual UI check pending |

| PROFILE-19 | Run ProfileStateStoreTests | Profile keys remain distinct; legacy data migrates to Default once, old shared keys are removed, and existing Default data is preserved | Qt unit test added |

| ART-01 | Open local audio/video with embedded cover art and no sidecar image | libVLC embedded artwork is shown after metadata parse; sidecar cover remains preferred when present | Source contract added; Windows file test pending |
| ART-02 | Open media with invalid, oversized or remote artwork metadata URL | Only canonical paths inside VLC art-cache roots are accepted; arbitrary local and remote metadata URLs are ignored | Source contract added; Windows file test pending |

| AUD-10 | Connect/disconnect Windows Bluetooth or USB headset, refresh device list and select each output | Player routes audio to the selected output; system default remains usable after device removal/restart | Source contract added; physical Windows 11 audio test pending |

| ART-03 | Media embeds a file URL to a path outside VLC's art cache | The application ignores the path and does not open arbitrary local files from media tags | Qt unit test covers canonical cache-root allowlist |

| LIC-02 | Generate the VLC plugin PE dependency audit in Native Windows CI | Build the staged runtime and run `Audit-VlcPluginImports.ps1` | Map enumerates VLC plugin DLLs and libVLC core DLLs; each direct import is classified as staged, Windows system, Windows API-set or unresolved; artifact contains JSON only and no app binaries | Source contract added; run #551 validation pending |


## Master Search parity checks

| Test ID | Action | Pass condition | State |
|---|---|---|---|
| SEARCH-01 | Search All sources, Library, Recently played and Favourites separately | Each scope returns only matching profile-local entries; duplicates across sources appear once | Qt query tests added; UI acceptance pending |
| SEARCH-02 | Apply Audio/Video type filter and A–Z/Z–A sort | Supported file types are classified correctly and result order is deterministic | Qt query tests added; UI acceptance pending |
| SEARCH-03 | Search by title/path using mixed case, then clear query | Matching is case-insensitive; clear button restores all items and an empty state is shown only when no results exist | Qt query tests added; UI acceptance pending |
| SEARCH-04 | Remove a result from each selected source scope | Only the selected source is modified; All sources retains explicit remove-from-all behavior | Source contract added; UI acceptance pending |

| SEARCH-05 | Search mixed local and HTTP media with query-string URL suffixes | Audio/video classification reads the URL path, preserves query parameters and case-sensitive paths; host/scheme duplicates are collapsed safely | Qt unit test added |
| SEARCH-06 | Select Other / playlists type | Returns non-audio/video entries such as subtitles and M3U playlists without including known audio/video formats | Qt unit test added |
| SEARCH-07 | Search by source scope and name sort | Library, Recently Played and Favourites scopes return only their profile-isolated source; A–Z/Z–A sorting and empty-state/count update correctly | Manual UI acceptance pending |
| SEARCH-08 | Master Search filter chips | Switch All, Audio, Video, Other and Playlists chips while changing the Source and Sort selectors | Exactly one chip stays selected; media results retain source/sort/query; Source disables for playlist mode; Other and Playlists return distinct result types | Source contract added; Windows 11 interaction acceptance pending |
| SEARCH-09 | Saved-playlist Search | Select Playlists, search saved Audio/Video names in the active profile, double-click or press Play, then Remove selected | Only saved playlist names appear; load restores the selected queue; Remove asks for confirmation and deletes only the selected profile/type playlist | Source contract added; Windows 11 profile interaction acceptance pending |
| SEARCH-10 | Artists & Albums Search | Select Artists & Albums, allow tag indexing to finish, search an artist or album, open a group and play its tracks | ID3v2.2/2.3/2.4, FLAC Vorbis comments and MP4 text metadata create the expected groups; case-only artist variants and duplicate paths collapse; same-name albums by different artists remain separate; Play group queues and starts tracks | MediaTagReader CTest and feature contracts pass; full Windows 11 library acceptance pending |

| AV-01 | Open Audio Library and select a parent folder | Audio list shows only tracks from the selected local folder; subfolders are separate scopes; All folders restores all audio | Qt query tests added; Windows UI acceptance pending |
| AV-02 | Open Video Library and select a parent folder | Video list shows only videos from the selected local folder; sorting A–Z/Z–A is deterministic | Qt query tests added; Windows UI acceptance pending |
| AV-03 | Browse HTTP library entries by host | Online streams are grouped by hostname and folder filter selects only that host | Qt query tests added; Windows UI acceptance pending |
| AV-04 | Search tagged local audio by Artists & Albums | Search by artist/album and open a group | Only real local tags are used; metadata scan runs off the UI thread; stale tags are refreshed after file changes; group tracks can be queued/played | MediaTagReader CTest and source contracts pass; Windows 11 acceptance pending |
| AV-05 | Browse Audio Library by Tracks, Artists and Albums | Change Browse selector between Tracks/Artists/Albums, then apply search, folder and sort | Tracks restores the artwork grid; Artists/Albums shows only real metadata groups from the selected folder with representative sidecar/embedded covers (up to 64 decoded cards); opening a group shows sorted tracks with Play group/Add to queue | Source contracts added; full Windows 11 interaction acceptance pending |

| HOME-07 | Home Aurora backdrop motion and theme colours | Switch General & Appearance Motion & Wave Animation through Full, Subtle and Off; change primary/companion accents and resize/scroll Home | Full and Subtle animate softly without blocking input or reducing text readability; Off stops the timer; the backdrop follows custom accent colours and remains behind Home cards; motion preference persists after restart | AuroraBackdrop implementation and feature contract added; Windows 11 visual/performance acceptance pending |
| HOME-06 | Add two library folders to one profile, switch profiles, then forget one folder in Manage folders | Home lists only the active profile’s saved folder registrations in a themed, bounded scroll area; Manage folders opens the existing rescan/forget workflow and refreshes the Home list after add/forget; profile changes reload the correct list; forgetting never deletes media files or existing Library entries | Source contract added; Windows 11 profile/persistence acceptance pending |
