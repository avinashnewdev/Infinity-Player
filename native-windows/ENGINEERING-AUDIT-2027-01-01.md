# Infinity Player native Windows — engineering audit

**Audit date:** 2027-01-01  
**Branch reviewed:** `native-windows` after PR #66 merge `4876911e6288ea6c4a824d502c8e27ef08b6b895` (source head `e12d9827c69efe1b5b10fd4b69c9a28219a90e9b`)  
**Feature baseline:** `f7116a1b7c05bf8486e438fe4cb49f55182fd5f0` (PR #64 merge)  
**Reference UI:** original `index.html` at `0fb9e6cfbe94491c392e46f007af3f71610d33a7`  
**Overall release state:** PR #66 is merged into `native-windows` as `4876911e6288ea6c4a824d502c8e27ef08b6b895`; its exact source head passed CI #975 (Release build, CTest 14/14, CodeQL 0 findings, 361 contracts and packaging/playback smoke checks). Visual/device acceptance, per-file legal clearance and trusted Authenticode signing remain blocked.

## 1. CI and build evidence

GitHub Actions Native Windows CI #975 completed successfully for PR #66 source head `e12d9827c69efe1b5b10fd4b69c9a28219a90e9b` (run `53110621814`, job `164463512721`). PR #66 subsequently merged into `native-windows` as `4876911e6288ea6c4a824d502c8e27ef08b6b895`. CI #975 included the stereo-balance/64-bin path, artwork fallback checks and all 361 source contracts. CodeQL reported **0 findings / 0 high-critical**; CTest passed 14/14. Baseline CI #948 and #968 remain historical validation references.

Observed successful job steps:
- Qt 6.8.3 installation including Qt Multimedia; pinned VLC 3.0.24 SDK/runtime download and SHA-256 verification.
- CMake configure and Release build.
- CTest: **14/14 passed, 0 failed**; total test time 4.21 seconds.
- CodeQL C++ security-extended analysis and SARIF findings review completed successfully.
- Native feature contracts: **all 361 named checks passed** in CI #975 (346 baseline checks plus 15 follow-up checks, including artwork matching/sidecar/response validation and the spectrum-gradient compile regression).
- Windows GUI subsystem verification.
- HLS, alternate audio, HEVC Main/Main10 and local MP3/FLAC/WAV/MP4-H.264-AAC VLC smoke tests passed.
- Candidate VLC staging: 140 DLLs during smoke (138 production candidates + 2 CI-only fixtures); CI-only outputs were removed before packaging.
- Dependency manifest / PE dependency audit / package notices generated; latest non-binary audit artifact #18390007893 uploaded (45,320 bytes; SHA-256 `f20b78073d5a54a1616ee2a827952bb558f2019793489b0f14420312954f0c18`).
- Portable ZIP created, extracted and launched successfully.
- Inno Setup installer built, silently installed, application launched, then uninstalled successfully.

Skipped intentionally: player and installer Authenticode signing; installer and portable ZIP binary artifact uploads. A skipped step is not a pass and the build is not a public release.

## 2. UI parity — source audit across all 17 areas

The source review compared the native implementation inventory and feature contracts with the original HTML reference. This is **not a pixel-perfect screenshot comparison**: the original and native apps could not both be rendered in an interactive Windows desktop in this execution environment. The new `scripts/Compare-NativeUiParityScreenshots.ps1` helper compares same-named, same-dimension PNG pairs and emits raw pixel-difference metrics; no reference/native screenshot pairs have been captured or reviewed yet. Every row below is source-level only; the target-PC screenshot/interaction pass remains outstanding.

| # | Area | Native implementation found / source-level result | Fix made in this audit | Remaining acceptance |
|---:|---|---|---|---|
| 1 | Home | Time-aware greeting, mood and saved-playlist rails, Daily Mix/Continue, Most Played, Recently Added/Played, import actions, folder list and profile-scoped playlist chips are present. Responsive feature card stack is source-wired. | No missing source interaction confirmed; preserve existing layout and no extra stats row. | Compare card/chip dimensions, artwork treatment, hover and compact/wide breakpoints on Windows 11. |
| 2 | Master Search | Source-scoped Library/History/Favourites filtering; All/Audio/Video/Other/Playlists/Artists & Albums filters; async tag grouping. | No unverified UI rewrite. | Match original grouped results, empty/loading states, search focus and large-library performance. |
| 3 | Audio Library | Native folder navigation, sorting, responsive icon-grid cards, Tracks/Artists/Albums index and queue actions. | No confirmed missing interaction from source review. | Pixel compare card sizes, cover hover, folder navigation and large-library behavior. |
| 4 | Video Library | Native folder navigation, sorting, poster cards with sidecar artwork and fallback. | No confirmed missing interaction from source review. | Verify poster rails, launch actions, resize and large-library behavior. |
| 5 | Now Playing / Full Player | libVLC surface, transport, seek, volume/speed, track selectors, streaming CC separate from offline subtitle load, gestures, fit/fill/stretch, zoom/crop, double-click fullscreen and Escape. | Verified fullscreen controls are scheduled to hide after 5 seconds and reappear on activity; no source rewrite justified. | Check actual surface continuity, brightness, gesture boundaries, subtitle/CC timing and overlay positions on Windows 11. |
| 6 | Queue / Playlists | Queue dock, reorder, repeat, shuffle, next/previous, M3U import/export and profile-scoped Audio/Video named playlists with load/save/rename/delete. | No confirmed missing source interaction from read-through. | Compare queue manager and playlist editing visuals; test real files and profiles. |
| 7 | Lyrics | LRC/SRT/VTT parsing, same-name sidecars, manual file load and LRCLIB search/fetch; cue display uses current and next lines. LRCLIB requests require HTTPS lrclib.net:443, forbid automatic redirects and have a 15-second timeout/2 MiB response cap. | Corrected only a stale DSP test diagnostic below; no lyric networking change was justified by current evidence. | Live LRCLIB lookup, real track matching, offset/synchronization, malformed/empty data and UI comparison on Windows 11. |
| 8 | Equalizer / Audio Output | PR #64 supplies decoded PCM → twenty actual biquad EQ bands (20 Hz–20 kHz) → bounded PCM ring → Qt QAudioSink. The follow-up source commits `c87ce427cdd931e64eecad3e4d8fc9af166975b9`, `00d458e840a6e1d9742d0ed816dd9efda35a4ab2` and `c3191ac049e2792f361ebf2e70e670f38375c595` keeps the twenty EQ controls but feeds the analyzer with 64 logarithmic bins from the 4096-sample FFT, rendered as a smooth gradient waveform. It also adds persisted stereo balance in the native PCM path, including EQ-bypass behavior. | Added left/centre/right pan processing, 64-bin FFT display feed, waveform renderer, DSP tests and source contracts; the 10-band fallback disables stereo balance instead of advertising unsupported behavior. | Full Qt/MSVC Release build, extended CTest, 361 source contracts, audio listening/device routing and waveform comparison on target Windows 11. |
| 9 | Settings — General & Appearance | Theme/glass/accent/background/wallpaper, motion level, waveform/transition and click-sound settings are present with scrollable tabs. | No speculative redesign. | Compare visual details, persistence, contrast and reduced-motion behavior on target PC. |
| 10 | Settings — Music | Native Music Settings exposes presets, custom EQ/preamp, sub-bass, pitch, sleep timer and persisted stereo balance on the 20-band PCM engine; the control is disabled on the ten-band VLC fallback. | Ported the original opt-in iTunes missing-album-art lookup: it is disabled by default, searches local title/artist tags after sidecar/embedded art, requires a title/artist-matching catalog result, rejects redirects and non-Apple or credentialed/nonstandard-port hosts, caps metadata/image payloads and decodes through the bounded image reader. Crossfade/gapless controls in original markup have no active event handlers in the reference snapshot; native keeps them unadvertised rather than adding nonfunctional controls. | Build and test the iTunes lookup with network disabled/enabled, malformed responses, redirects, oversized payloads and no-match tracks; listen-test balance, sub-bass, pitch and timer on Windows 11. |
| 11 | Settings — Profile & Folders | Profile-scoped library/history/favourites/playlists, manage/switch/edit and folder management, avatar/bio and backup/restore. | No missing source control confirmed. | Verify dialogs, persistence, folder scan and backup restore with real user data. |
| 12 | IPTV / M3U / M3U8 | Local/remote M3U import, M3U/M3U8 export, channel metadata, shared queue, named IPTV lists, reconnect policy and audio-track refresh. | Existing HLS/alternate-audio smoke path confirmed; no provider-specific speculative fix. | Test real provider streams, auth, audio renditions, subtitles and reconnect on Windows 11. |
| 13 | XMLTV / EPG | Local/remote XMLTV import/refresh, bounded 25 MiB input and 20-second deadline, no external DTD fetch, capped non-downgrade redirects, ID-first channel matching and UTC parser. | No source defect identified from static review/CI. | Validate real provider feeds, current programme/local-time rendering and guide-to-channel playback. |
| 14 | Online Video / YouTube | Bundled yt-dlp resolver, separate DASH audio/video input-slave, resolution cap, caption and playlist paths, bounded retries/timeouts/cancellation. | CI's best-effort extractor smoke passed; no unobserved live-stream patch made. | Real YouTube DASH sync, caption timing, playlist import and extractor failure handling on Windows 11. |
| 15 | Profile Dialogs / Login-Switch / Edit | Native create/delete/switch/edit/save profile dialogs, avatar and bio handling. | No missing source action confirmed. | Visual compare and verify persistence/backup restoration on Windows 11. |
| 16 | Visual Effects / Transitions | Animated Aurora backdrop, Full/Subtle/Off motion, waveform progress, page fades and local click feedback. | No speculative animation change; preserve existing implementation. | Compare exact Aurora/hover motion and all reduced-motion states against original. |
| 17 | Installer / App Identity | CI built Windows Release executable, portable ZIP and Inno Setup installer; installer install/launch/uninstall and portable extract/launch passed. | Corrected release/audit docs and added draft dependency/SBOM evidence. | Legal clearance, certificate/signature, clean end-user PC acceptance and explicit release approval before binary publication. |

**Interpretation:** implementation inventory/source-contract review is complete for all 17; pixel-perfect UI parity is not certified. The repository's `UI-PARITY-MATRIX.md` correctly remains `Partial` for visual acceptance.

## 3. Audio and video logic-level review

### 20-band EQ and FFT

- `AudioDspProcessor.h`: 20 centre frequencies from 20 Hz to 20 kHz, per-channel biquad peaking filters, gains clamped to ±20 dB, bounded preamp, bypass and a 4096-sample windowed FFT mapped to 64 logarithmic display bins over the original HTML's 20 Hz–18 kHz range. The visualizer smoothing now follows the reference's faster attack (0.68 new / 0.32 previous), slower release (0.84 previous) and 0.003 noise floor.
- `MediaController.cpp`: libVLC decoded PCM callbacks call DSP then `NativeAudioOutput::writeFloatSamples`; Qt output format remains stable after callback registration; fallback VLC equalizer remains separately labelled.
- `AudioPcmRingBuffer.h`: bounded, mutex-protected sequential ring; overflow retains latest PCM and short reads return only queued bytes.
- Tests: `AudioDspProcessorTests` now also checks stereo-balance centre identity, left/right extremes, clamping, mono passthrough and the logarithmic 64-bin 1.25 kHz mapping; `AudioPcmRingBufferTests` covers ordered partial reads/overflow/drain.
- Automated evidence: the extended `AudioDspProcessorTests` and `AudioPcmRingBufferTests` passed in CTest **14/14** in CI #975. This verifies DSP calculations and ring-buffer logic, not audible output or physical device routing on the target PC.

The 17-area source audit identified no safe code rewrite for most screen areas without pixel/interaction evidence; the Music Settings online artwork lookup is now implemented behind an opt-in setting; transitions/PiP remain deliberately unadvertised because the current native architecture cannot guarantee them. All 17 parity statuses remain Partial pending target-machine comparison.

The PR #66 QPainter analyzer uses the HTML canvas's bottom waveform baseline, 76% plot-height response, multi-stop tinted fill, 4 px gradient stroke and 0.92 line opacity. These remain source-level comparisons, not captured pixel-diff results. The consolidated latest head passed Release build, CTest, CodeQL, all 361 contracts and the hosted playback/package smoke tests in CI #975. Pixel comparison and physical Windows 11 acceptance remain outstanding.

### Lyrics and LRCLIB

- `LyricsParser.cpp` parses multi-timestamp LRC plus SRT/WebVTT cue text and stable-sorts timestamps.
- `refreshSynchronizedLyrics` selects current cue using `upper_bound` and renders next cue separately.
- LRCLIB API builder validates exact HTTPS host/port, manual redirect policy, 15 s timeout, 20 result limit, safe integer IDs, rejects instrumentals and caps accepted lyrics at 2 MiB.
- Dedicated parser/client tests and CI feature contracts passed. Live service availability and real listening sync remain manual acceptance.

### Video fit/aspect/crop

- `VideoViewportTransform.h` clamps zoom and edge values, calculates viewport geometry and reduces display aspect ratios.
- `applyVideoDisplayMode` chooses viewport ratio for Fill/Stretch and preserves configured aspect/crop for Fit/other modes.
- `VideoViewportTransformTests` covers default geometry, 2x zoom, independent edge stretch, asymmetric translation, clamps, empty viewport, 16:9/4:3 and non-standard ratios. CTest passed.
- This is mathematical/source coverage; it does not replace actual rendering comparison for all video source aspect ratios.

### Fullscreen / mini-player

- Fullscreen state saves/restores navigation and queue visibility, auto-hides controls/cursor after 5 seconds, reveals controls on input, supports double-click and Escape.
- Mini-player is a separate Qt tool window with optional always-on-top, shared media surface, previous/next, ±10 s, play/pause/stop, volume and More actions.
- Source hooks and feature contracts are present. Actual window activation/z-order, video surface continuity and display scaling still require Windows 11.

### Playback tests without a user's physical hardware

CI #975 on the PR #66 source head confirms synthetic HLS, alternate audio, HEVC Main, HEVC Main10, MP3, FLAC, WAV and MP4-H.264-AAC playback smoke passed. YouTube extraction smoke is best-effort and passed for its redacted probe. These are hosted-runner tests, not a user's real provider/stream or GPU hardware validation.

## 4. Dependency/SBOM deliverables

- `NATIVE-DEPENDENCY-SBOM-DRAFT.spdx.json`: SPDX 2.3 aggregate draft for application, Qt 6.8.3, VLC/libVLC 3.0.24, VLC plugin candidate set, FFmpeg, yt-dlp 2026.12.06, Deno 2.9.9 and Microsoft VC++ Redistributable.
- `VLC-DLL-LICENSE-MAPPING-DRAFT.json`: 138 production plugin candidate records plus four root runtime DLL records. All 142 records now contain the exact CI #975 staging SHA-256, byte size and reported file version, matched by staged path against the two allowlist reports. Per-DLL source component, licence, copyright, complete runtime dependency and redistribution conclusion remain `NOASSERTION`/unresolved. Two CI-only fixtures and excluded files are separately identified.
- `RELEASE-LEGAL-OBLIGATIONS-DRAFT.md`: Qt, libVLC/VLC plugin, FFmpeg/codec, yt-dlp GPLv3+, Deno, MSVC, patent, proprietary-boundary and signing obligations.

The SPDX aggregate and per-DLL legal mapping remain **DRAFT — LEGAL REVIEW PENDING** and do not grant redistribution approval. CI #975 artifact #18390007893 (45,320 bytes; archive SHA-256 `f20b78073d5a54a1616ee2a827952bb558f2019793489b0f14420312954f0c18`) contains a 242-file runtime dependency manifest (manifest SHA-256 `fbe246859f52dca5039162a85a02f4c363e46acc286ee68ee7e714c20a30443d`), per-file allowlist evidence for 138 production VLC plugin candidates plus four root DLLs, and a 140-module PE import map (620 direct imports, zero unresolved direct imports, zero delay-load imports). All 142 candidate DLL hashes/sizes/versions are now populated in `VLC-DLL-LICENSE-MAPPING-DRAFT.json`. See `NATIVE-CI975-AUDIT-RECONCILIATION.md`. These are CI runtime/staging hashes, not frozen installer or portable ZIP hashes; re-run the reconciliation against the final approved package.

CI #975 runtime inspection found a Qt deployment bloat issue: 43 debug-suffixed Qt DLLs (37.32 MiB), 40 Designer/Help/QML tooling/SQL plugin files (23.15 MiB), and 13 byte-identical plugin path pairs (3.13 MiB duplicated). The build script previously copied the whole Qt SDK `plugins` tree after `windeployqt`. A source fix now directs `windeployqt` to the app-local plugin directory and removes the blanket SDK-tree copy. This is not verified until a fresh Release build's manifest confirms the extra files are gone and all required plugins still load. See `QT-RUNTIME-PRUNING-REVIEW.md`.

## 5. Remaining blockers

1. **Windows 11 visual parity:** run the 39-check script `scripts/Invoke-Windows11Acceptance.ps1` on the target PC and capture screenshots/observations for every UI area. The hosted CI cannot see the user's desktop.
2. **Physical audio:** test system-default, Bluetooth and USB endpoints, known test tones, IPTV audio/alternate renditions, video sync, output switching, clipping, latency and long-session stability.
3. **GPU/video:** validate actual GT 710 driver/HEVC Main/Main10 decode path, software fallback, aspect modes, brightness, captions and fullscreen/mini-player continuity.
4. **Real services/providers:** test actual IPTV credentials/streams, XMLTV provider data, LRCLIB live requests and YouTube DASH/captions.
5. **Legal clearance:** obtain exact binary-per-file source/licence/notice mapping, Qt relink/source compliance, VLC/FFmpeg/yt-dlp GPL obligations, MSVC REDIST verification and codec patent review for distribution countries.
6. **Authenticode:** configure a valid trusted CA certificate and secret values; CI signing was skipped.
7. **Public delivery:** do not enable `ALLOW_NATIVE_TEST_ARTIFACTS` or distribute binaries until the legal and release gates are signed off.

## 6. CI run references

- [Native Windows CI #948](https://github.com/avinashnewdev/Infinity-Player/actions/runs/53077654462) — run ID `53077654462`, job ID `164359730407`, PR #64 baseline commit `f7116a1b7c05bf8486e438fe4cb49f55182fd5f0`.
- [Documentation CI #951](https://github.com/avinashnewdev/Infinity-Player/actions/runs/53080378002) — run ID `53080378002`, PR #65 head `18e5538cdf49be13df060e81113a82c8ada0121a`; Release build and CodeQL passed.
- [Native Windows CI #975](https://github.com/avinashnewdev/Infinity-Player/actions/runs/53110621814) — run ID `53110621814`, job ID `164463512721`, PR #66 source head `e12d9827c69efe1b5b10fd4b69c9a28219a90e9b`; Release build, CTest 14/14, CodeQL 0 findings, all 361 contracts and configured smoke/package checks passed. Authenticode signing and public binary uploads were skipped.
- [PR #65](https://github.com/avinashnewdev/Infinity-Player/pull/65) merged to `native-windows` as `aa88cafd986949330eae3d41e55b684e52820e23`.
