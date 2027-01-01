# Native Windows licensing audit — evidence and release decision

Audit date: 2027-01-01  
Scope: current native-windows packaging configuration for proprietary Infinity Player distribution and separately licensed bundled components.  
Status: BLOCKED — preliminary engineering review complete; legal and exact-binary clearance incomplete.

This is an engineering evidence record, not legal advice or a legal opinion. It distinguishes upstream licence information from the exact contents of the Windows package. A third-party executable being a separate process does not, by itself, establish that redistribution of the complete installer is compliant.

## 1. Package configuration examined

The current Windows workflow:
- builds against Qt 6.8.3 (Widgets, Network, Concurrent, Gui, Multimedia);
- downloads the VLC 3.0.24 Windows SDK/runtime and verifies its archive hash;
- deploys the Qt runtime with windeployqt;
- deploys VLC runtime DLLs and stages only the playback-focused candidate entries in VLC-PLUGIN-ALLOWLIST.json (with two CI-only dummy output plugins temporarily added for smoke tests and removed before packaging);
- packages yt-dlp 2026.12.06 as yt-dlp.exe, with its upstream LICENSE and THIRD_PARTY_LICENSES.txt;
- packages Deno 2.9.9 with its upstream MIT licence;
- deploys the MSVC runtime and the official Microsoft Visual C++ Redistributable bootstrapper;
- builds an installer and portable ZIP, while public artifact uploads are gated.

The earlier 385-runtime-file / 360-VLC-plugin inventory is a historical full-runtime baseline, not the current package candidate. The current merged integration stages 138 production VLC plugin candidates and four root runtime DLL candidates. The latest post-merge engineering audit is summarized in Section 2B; this is still not legal clearance.

## 2. Component findings

| Component | Upstream licence evidence | Preliminary implication for this package | Decision |
|---|---|---|---|
| Qt 6.8.3 | Qt offers commercial terms and open-source terms. The open-source route is LGPLv3 for eligible modules; some Qt modules are GPLv3-only. Qt also ships third-party code. | The app currently uses Widgets, Network, Concurrent, Gui and Multimedia and dynamically deploys Qt DLLs. The exact Qt module/plugin/SBOM inventory (including the newly added Multimedia audio sink module), applicable licence texts, corresponding source/offer, relinking/replacement process and end-user instructions still need to be archived and validated. Do not assume the Qt licence alone clears every Qt plugin. | NOT CLEARED |
| libVLC 3.0.24 | VideoLAN describes libVLC as LGPLv2-or-later, while VLC itself is GPLv2-or-later and some dependencies can affect the effective licence. | Dynamic libVLC linking may be compatible with a proprietary app only if the exact LGPL obligations are met. This does not clear the separate VLC plugin DLLs. | NOT CLEARED |
| VLC plugin candidate | VideoLAN distinguishes libVLC from VLC/plugin licensing; follow-up staging now selects 138 playback-focused production plugins and excludes x264/x265 encoders, FAAD pending separate review and unused output/GUI/discovery groups. | The candidate is an engineering reduction only. Every retained DLL and transitive dependency still needs upstream source/version/licence mapping and a legal redistribution review. | NOT CLEARED — RELEASE BLOCKER |
| x264 / x265 | VideoLAN's VLC inventory identifies x264 and x265 as GPLv2-or-later components; x265's upstream documentation also describes a separate commercial licence. | The historical full-runtime baseline included x264/x265 encoder plugin DLLs. The follow-up engineering candidate excludes those unneeded encoders; the exact reduced package still needs fresh CI confirmation and review of decoder dependencies and H.264/HEVC patent questions. | HIGH-RISK BLOCKER |
| FFmpeg / libavcodec | FFmpeg describes the base project as LGPLv2.1-or-later, but GPL-covered options/components make the build GPL. | The exact VLC 3.0.24 FFmpeg build configuration, linked libraries, enabled GPL options and plugin dependencies have not been inventoried. | NOT CLEARED |
| yt-dlp 2026.12.06 Windows executable | yt-dlp's upstream README says the project source is Unlicense, but PyInstaller-bundled executables include GPLv3-or-later code and the combined executable is GPLv3-or-later. | The workflow distributes the Windows .exe, not just the Unlicense source tree. Verify the pinned tag's own README, exact binary, complete third-party licence file, corresponding source and all GPLv3 obligations. The fact that Infinity Player launches yt-dlp as a separate process is not a blanket compliance exemption. | NOT CLEARED |
| Deno 2.9.9 | Upstream Deno runtime is distributed under MIT terms. | Retain the pinned version's exact MIT licence and copyright notice in the package; confirm the release-source hash and bundled file are the same release. | NOTICE PRESENT; VERIFY PACKAGE |
| Microsoft Visual C++ runtime | Microsoft limits redistribution of the runtime package and individual binaries to licensed Visual Studio users and applicable Microsoft Software License Terms / REDIST list. | Verify the actual runtime files and bootstrapper against the toolchain's current REDIST list. A valid Authenticode signature proves publisher/integrity, not redistribution permission. | NOT CLEARED |
| H.264 / AVC patent rights | Via Licensing's AVC/H.264 portfolio expressly covers use in media-player and personal-computer software, among other product types. | Copyright licences do not provide patent rights. Applicability, thresholds, geography, product role and distribution route need specialist review. | NOT CLEARED |
| HEVC / H.265 patent rights | Access Advance states its pool licenses HEVC decoders/encoders in consumer products, including software and desktop-PC categories. | A free download is not automatically exempt. Determine applicable pool coverage, territories, exemptions and royalties for the exact decoder distribution. x265 software copyright terms and HEVC patent rights are separate questions. | NOT CLEARED |
| AAC and other codecs | The current package can expose AAC and other codec implementations through VLC plugins. | Identify actual implementations and applicable copyright/patent licences by exact DLL and territory; current source/package inventory is insufficient. | NOT CLEARED |

## 2A. Exact Windows package inventory snapshot

The pre-allowlist baseline inventory is available from [Native Windows CI run #762](https://github.com/avinashnewdev/Infinity-Player/actions/runs/51269076451), artifact **InfinityPlayer-Dependency-Licensing-Audit** (artifact ID `17637151316`, generated 2026-12-24; ZIP SHA-256 `a628308eadaddc6f86a27a3d3de742602c76e3836c2abfd15762c66a7676c327`). It audits the original full plugin runtime before the new candidate staging change. The 138-entry plugin candidate, four-DLL root runtime candidate, and their staging reports require a fresh follow-up CI artifact before they can be treated as an observed package result.

`sha256:fe11372507715cded335f45b1ab1fbfe3fe3fb55f17a92fb79dfc7db1a925d91`

The manifest reports:
- **385 runtime files** in the staged `Release` directory: 381 DLLs, 2 EXEs and 2 JARs.
- **362 files under `plugins/`**: 360 VLC plugin DLLs and two Java Blu-ray libraries.
- The PE import map covers **362 modules**: the 360 VLC plugin DLLs plus `libvlc.dll` and `libvlccore.dll`. It records **1,600 direct imports**: 352 resolved to staged DLLs, 1,248 to Windows system DLLs, zero Windows API-set imports and zero unresolved direct imports.
- The Run #762 snapshot is the historical full-runtime baseline, not the new staged package. It records 360 VLC plugin DLLs. The follow-up allowlist defines 138 production candidates plus two temporary CI-only output modules; fresh CI must verify that test-only modules are absent from the final package. Every retained DLL still needs individual source/licence review.
- Identified codec plugin paths include `plugins/codec/libx264_plugin.dll`, `libx26410b_plugin.dll`, `libx265_plugin.dll`, `libfaad_plugin.dll` and `libavcodec_plugin.dll`. The manifest records SHA-256 for each; the five listed codec files are not an approved redistribution set.
- `yt-dlp.exe` reports version 2026.12.06 and SHA-256 `ac8abef21e2c2a6a341cff7969b05497aad40390b22beb5ab1bd1cdcf8792df5`.
- `deno.exe` reports version 2.9.9 and SHA-256 `0c4af03c7512cd49fb3133539a75d4df13359ea4dc60fbf0029c8303ec061b88`.
- `libvlc.dll` reports version 3.0.24 and SHA-256 `c0b1bedbc8e11267b39111733920a6af73d08791e333e4f8902eaffe4daf6db9`; `libvlccore.dll` reports version 3.0.24 and SHA-256 `c089f281affe1e85c61edd5996c2b496191f82fa5cdc7ef709b0c09bf754cdbe`.

The JSON manifest records path, byte size, Windows file version/product (where available) and SHA-256 per file. The audit script now records direct imports from Microsoft `dumpbin /DEPENDENTS` and separately parses delay-load import tables from `dumpbin /IMPORTS` into `delayLoadImports` with their own resolution counts. The Run #762 artifact contains the newer direct and delay-load reporting schema. Its baseline was generated before allowlist staging, so a follow-up CI run must regenerate the import map against the reduced candidate set. This remains useful evidence for staging and triage, but it is **not a complete transitive runtime graph**: runtime `LoadLibrary`, COM activation and other dynamically discovered dependencies may not appear. Zero unresolved direct or delay-load imports does not prove licensing compatibility, completeness of the runtime dependency graph or successful playback. Neither file maps every plugin to its exact licence/source revision, so per-file legal review is still required. The package remains a candidate, not approved for redistribution.

## 2C. Qt Multimedia addition in PR #64

PR #64 introduced Qt Multimedia as a direct application dependency to provide QAudioSink output for decoded PCM, with a twenty-band DSP and FFT path. The Qt installer action requests qtmultimedia; CI stages and checks the multimedia plugin path. PR #64 was merged into `native-windows` as commit `f7116a1b7c05bf8486e438fe4cb49f55182fd5f0`. Post-merge Native Windows CI #948 completed successfully: Release build, 14/14 CTest, CodeQL/SARIF review, native feature contracts, HLS/HEVC/local playback smoke, dependency audit, installer install/launch/uninstall and portable ZIP extract/launch all passed. Signing and public binary uploads were skipped. The CI run does not prove audible output/device routing or legal clearance; real Windows 11 audio, IPTV/video-sync and Bluetooth/USB acceptance remain pending.

## 2B. Latest reduced-candidate engineering audit

Native Windows CI [run #975](https://github.com/avinashnewdev/Infinity-Player/actions/runs/53110621814) completed successfully for PR #66 source head `e12d9827c69efe1b5b10fd4b69c9a28219a90e9b`, later merged into `native-windows`. Its latest dependency/licensing audit artifact [#18390007893](https://github.com/avinashnewdev/Infinity-Player/actions/runs/53110621814) (45,320 bytes; artifact SHA-256 `f20b78073d5a54a1616ee2a827952bb558f2019793489b0f14420312954f0c18`; expires 2027-01-15) includes `DEPENDENCY-MANIFEST.json`, `VLC-PLUGIN-PE-DEPENDENCIES.json`, both staging allowlist reports, notices and release audit documents. It reports 242 package-manifest files and a PE import map for 140 VLC modules: 620 direct imports, zero unresolved direct imports, zero delay-load imports and zero unresolved delay-load imports.

- 138 production VLC plugin candidates staged by the reduced playback-focused allowlist.
- Four root runtime DLL candidates.
- 140 VLC plugin/core modules included in the static PE import audit.
- 620 direct imports, zero unresolved direct imports and zero delay-load imports.

These are engineering inventory and static-import results from the reduced candidate. They do not prove that every runtime-loaded dependency is present, that every plugin has compatible redistribution terms, or that patent rights are cleared. Runtime LoadLibrary/COM dependencies and exact plugin source revisions still require review. The historical 360-plugin full-runtime inventory in Section 2A is retained for comparison only and must not be presented as the current staged candidate.

PR #63's path-filter fix and its baseline CI #932 remain historical references. CI #975 is the latest reduced-candidate evidence for this follow-up branch; it does not replace per-plugin legal review or physical target-machine acceptance.

## 3. Non-negotiable release blockers

1. Freeze a candidate package. Generate the final installer and portable ZIP from one commit. Produce a machine-readable manifest containing every EXE, DLL, Qt plugin, VLC plugin, codec library, version, SHA-256, source URL and licence.
2. Map plugin dependencies. For each VLC plugin, record direct and transitive dependencies, copyright holder, exact licence file, source archive/revision, build flags and redistribution conditions. Review plugin dependencies, not only top-level DLL names.
3. Confirm the proprietary distribution route. Original Infinity Player materials remain under the proprietary notice. For the selected Qt, libVLC, VLC plugins, FFmpeg, yt-dlp, Deno and MSVC components, document each exact licence and satisfy their notices, corresponding-source, relinking, redistribution and recipient-rights obligations. Do not apply the project notice to third-party components or restrict rights granted by their licences.
4. Rebuild a minimal runtime. The 138-entry engineering candidate is now defined in VLC-PLUGIN-ALLOWLIST.json and wired into the CI/local build staging path. Playback-smoke-test it, inspect the resulting staging report, then repeat the dependency and licence scan against the exact candidate package. Do not publish until legal approval is documented.
5. Resolve yt-dlp's binary obligations. Verify the pinned 2026.12.06 tag and binary, retain all bundled notices, locate and archive the corresponding source and confirm the chosen distribution arrangement is compatible with Infinity Player's licence.
6. Complete Qt / MSVC compliance. Archive Qt's exact SBOM and licence texts, source or compliant offers, replacement/relinking instructions, and end-user installation information. Verify every MSVC runtime item against the applicable REDIST list.
7. Obtain patent review. Check AVC/H.264, HEVC/H.265, AAC and other enabled codecs in every country where the app will be offered. Obtain specialist advice; successful playback or open-source copyright licensing does not resolve patent rights.
8. Sign off the exact build. Attach the approved dependency manifest, notices, source/relink package, patent/licensing decision and reviewer/date to the release record. Only then enable artifact upload and public release.

## 4. Current decision

- The historical all-VLC-plugins baseline is NOT approved for public binary redistribution. The reduced candidate is also NOT legally cleared until every retained plugin, its linked/runtime dependencies and all GPL/LGPL/source/notices obligations have been reviewed.
- ALLOW_NATIVE_TEST_ARTIFACTS must remain disabled for public distribution; test artifacts must not be described as cleared releases.
- Code signing is a separate trust/integrity control. It does not cure any copyright, copyleft, source-offer or patent issue.
- The current release gate remains BLOCKED. The latest reduced-candidate evidence is CI #975 and audit artifact #18390007893 (Section 2B); Run #762 remains the historical full-runtime pre-allowlist baseline. Per-plugin source/licence/dependency mapping, exact installer/portable package hash reconciliation, Qt/libVLC/FFmpeg/yt-dlp/MSVC obligations and territory-specific patent clearance remain outstanding.

## 5. Primary upstream references

- Qt 6 licensing: https://doc.qt.io/qt-6.8/licensing.html
- Qt LGPL obligations: https://www.qt.io/development/open-source-lgpl-obligations
- Qt 6.8 SBOM documentation: https://doc.qt.io/qt-6/sbom.html
- VideoLAN VLC / libVLC licensing: https://github.com/videolan/vlc#license
- FFmpeg licence and legal considerations: https://ffmpeg.org/legal.html
- x265 licence and commercial option: https://github.com/videolan/x265/blob/master/doc/reST/introduction.rst
- yt-dlp licensing notes: https://github.com/yt-dlp/yt-dlp#licensing
- Deno source and licence: https://github.com/denoland/deno/tree/v2.9.9
- Microsoft Visual C++ redistribution: https://learn.microsoft.com/en-us/cpp/windows/redistributing-visual-cpp-files
- AVC/H.264 patent portfolio: https://www.via-la.com/licensing-programs/avc-h-264/
- HEVC Advance licensing scope: https://accessadvance.com/topic-what-do-we-license/

The root-runtime candidate also removes the legacy `axvlc.dll` ActiveX/COM wrapper and keeps only `libvlc.dll`, `libvlccore.dll`, `D3Dcompiler_47.dll` and `opengl32sw.dll`. This is not legal approval; dynamic LoadLibrary/COM dependencies and the exact retained runtime DLL obligations still need review.


## 6. Follow-up PCM UI branch — dependency impact and release gate

PR #66 merged the `feature/native-stereo-balance` follow-up into `native-windows` as `4876911e6288ea6c4a824d502c8e27ef08b6b895`. It adds stereo-balance DSP, a 64-bin logarithmic FFT presentation and QPainter waveform rendering. CI #975 passed its Release build, CTest 14/14, CodeQL with 0 findings and all 361 source contracts. The source changes add no new third-party runtime, SDK, codec, Qt module or VLC plugin; the audio runtime still relies on the Qt Multimedia QAudioSink / libVLC path introduced in PR #64.

CI #975 regenerated the 242-file Release runtime manifest, VLC plugin/root allowlist hash reports and VLC PE import map, and uploaded artifact #18390007893. The per-DLL draft now records CI #975 SHA-256, byte size and reported version for all 138 production plugin candidates plus four root runtime DLLs (142 total), matched by exact staged path. Source-component mapping, each DLL's licence/copyright, complete dynamic dependency closure and redistribution conclusions remain unresolved. This is not the final signed installer/portable release: after the legal allowlist is approved, regenerate and reconcile the complete EXE/DLL/plugin/notice inventory and hashes against both final package formats. The SBOM and legal map remain drafts and cannot be used as legal sign-off.
