# Native Windows licensing audit — evidence and release decision

Audit date: 2026-12-22  
Scope: current native-windows packaging configuration for proprietary Infinity Player distribution and separately licensed bundled components.  
Status: BLOCKED — preliminary engineering review complete; legal and exact-binary clearance incomplete.

This is an engineering evidence record, not legal advice or a legal opinion. It distinguishes upstream licence information from the exact contents of the Windows package. A third-party executable being a separate process does not, by itself, establish that redistribution of the complete installer is compliant.

## 1. Package configuration examined

The current Windows workflow:
- builds against Qt 6.8.3 (Widgets, Network, Concurrent, Gui);
- downloads the VLC 3.0.24 Windows SDK/runtime and verifies its archive hash;
- deploys the Qt runtime with windeployqt;
- copies the entire VLC plugins directory and VLC runtime DLLs;
- packages yt-dlp 2026.12.06 as yt-dlp.exe, with its upstream LICENSE and THIRD_PARTY_LICENSES.txt;
- packages Deno 2.9.9 with its upstream MIT licence;
- deploys the MSVC runtime and the official Microsoft Visual C++ Redistributable bootstrapper;
- builds an installer and portable ZIP, while public artifact uploads are gated.

The CI candidate snapshot recorded 385 runtime files and 360 VLC plugin DLLs, including libx264_plugin.dll, libx26410b_plugin.dll, libx265_plugin.dll, libfaad_plugin.dll and libavcodec_plugin.dll. See Section 2A for the exact artifact and hashes; this is still a candidate inventory, not licence clearance.

## 2. Component findings

| Component | Upstream licence evidence | Preliminary implication for this package | Decision |
|---|---|---|---|
| Qt 6.8.3 | Qt offers commercial terms and open-source terms. The open-source route is LGPLv3 for eligible modules; some Qt modules are GPLv3-only. Qt also ships third-party code. | The app currently uses Widgets, Network, Concurrent and Gui and dynamically deploys Qt DLLs. The exact Qt module/plugin/SBOM inventory, LGPL texts, corresponding source/offer, relinking/replacement process and end-user instructions still need to be archived and validated. Do not assume the Qt licence alone clears every Qt plugin. | NOT CLEARED |
| libVLC 3.0.24 | VideoLAN describes libVLC as LGPLv2-or-later, while VLC itself is GPLv2-or-later and some dependencies can affect the effective licence. | Dynamic libVLC linking may be compatible with a proprietary app only if the exact LGPL obligations are met. This does not clear the separate VLC plugin DLLs. | NOT CLEARED |
| VLC plugin directory | VideoLAN distinguishes libVLC from VLC/plugin licensing; the workflow copies the full plugin directory without an approved per-file allowlist. | A full plugin directory can include GPL and differently licensed modules. The current package cannot be approved for redistribution until each DLL and its transitive dependencies are identified, licensed and checked. | HIGH-RISK BLOCKER |
| x264 / x265 | VideoLAN's VLC inventory identifies x264 and x265 as GPLv2-or-later components; x265's upstream documentation also describes a separate commercial licence. | The current package inventory includes x264/x265 plugin DLLs. Remove unneeded encoder plugins from a player-only runtime, or obtain appropriate commercial rights and satisfy the applicable GPL obligations. Removing encoder plugins does not remove all H.264/HEVC decoder patent questions. | HIGH-RISK BLOCKER |
| FFmpeg / libavcodec | FFmpeg describes the base project as LGPLv2.1-or-later, but GPL-covered options/components make the build GPL. | The exact VLC 3.0.24 FFmpeg build configuration, linked libraries, enabled GPL options and plugin dependencies have not been inventoried. | NOT CLEARED |
| yt-dlp 2026.12.06 Windows executable | yt-dlp's upstream README says the project source is Unlicense, but PyInstaller-bundled executables include GPLv3-or-later code and the combined executable is GPLv3-or-later. | The workflow distributes the Windows .exe, not just the Unlicense source tree. Verify the pinned tag's own README, exact binary, complete third-party licence file, corresponding source and all GPLv3 obligations. The fact that Infinity Player launches yt-dlp as a separate process is not a blanket compliance exemption. | NOT CLEARED |
| Deno 2.9.9 | Upstream Deno runtime is distributed under MIT terms. | Retain the pinned version's exact MIT licence and copyright notice in the package; confirm the release-source hash and bundled file are the same release. | NOTICE PRESENT; VERIFY PACKAGE |
| Microsoft Visual C++ runtime | Microsoft limits redistribution of the runtime package and individual binaries to licensed Visual Studio users and applicable Microsoft Software License Terms / REDIST list. | Verify the actual runtime files and bootstrapper against the toolchain's current REDIST list. A valid Authenticode signature proves publisher/integrity, not redistribution permission. | NOT CLEARED |
| H.264 / AVC patent rights | Via Licensing's AVC/H.264 portfolio expressly covers use in media-player and personal-computer software, among other product types. | Copyright licences do not provide patent rights. Applicability, thresholds, geography, product role and distribution route need specialist review. | NOT CLEARED |
| HEVC / H.265 patent rights | Access Advance states its pool licenses HEVC decoders/encoders in consumer products, including software and desktop-PC categories. | A free download is not automatically exempt. Determine applicable pool coverage, territories, exemptions and royalties for the exact decoder distribution. x265 software copyright terms and HEVC patent rights are separate questions. | NOT CLEARED |
| AAC and other codecs | The current package can expose AAC and other codec implementations through VLC plugins. | Identify actual implementations and applicable copyright/patent licences by exact DLL and territory; current source/package inventory is insufficient. | NOT CLEARED |

## 2A. Exact Windows package inventory snapshot

The latest candidate-runtime inventory is available from [Native Windows CI run #716](https://github.com/avinashnewdev/Infinity-Player/actions/runs/51067717937), artifact **InfinityPlayer-Dependency-Licensing-Audit** (artifact ID `17552665751`, generated 2026-12-22 13:05 UTC; 14-day retention). The artifact ZIP SHA-256 is:

`sha256:fe11372507715cded335f45b1ab1fbfe3fe3fb55f17a92fb79dfc7db1a925d91`

The manifest reports:
- **385 runtime files** in the staged `Release` directory: 381 DLLs, 2 EXEs and 2 JARs.
- **362 files under `plugins/`**: 360 VLC plugin DLLs and two Java Blu-ray libraries.
- The PE import map covers **362 modules**: the 360 VLC plugin DLLs plus `libvlc.dll` and `libvlccore.dll`. It records **1,600 direct imports**: 352 resolved to staged DLLs, 1,248 to Windows system DLLs, zero Windows API-set imports and zero unresolved direct imports.
- The full plugin directory is still deployed, not a minimal allowlist. Every VLC plugin DLL in the snapshot reports VLC file version 3.0.24.
- Identified codec plugin paths include `plugins/codec/libx264_plugin.dll`, `libx26410b_plugin.dll`, `libx265_plugin.dll`, `libfaad_plugin.dll` and `libavcodec_plugin.dll`. The manifest records SHA-256 for each; the five listed codec files are not an approved redistribution set.
- `yt-dlp.exe` reports version 2026.12.06 and SHA-256 `ac8abef21e2c2a6a341cff7969b05497aad40390b22beb5ab1bd1cdcf8792df5`.
- `deno.exe` reports version 2.9.9 and SHA-256 `0c4af03c7512cd49fb3133539a75d4df13359ea4dc60fbf0029c8303ec061b88`.
- `libvlc.dll` reports version 3.0.24 and SHA-256 `c0b1bedbc8e11267b39111733920a6af73d08791e333e4f8902eaffe4daf6db9`; `libvlccore.dll` reports version 3.0.24 and SHA-256 `c089f281affe1e85c61edd5996c2b496191f82fa5cdc7ef709b0c09bf754cdbe`.

The JSON manifest records path, byte size, Windows file version/product (where available) and SHA-256 per file. The audit script now records direct imports from Microsoft `dumpbin /DEPENDENTS` and separately parses delay-load import tables from `dumpbin /IMPORTS` into `delayLoadImports` with their own resolution counts. The published Run #716 artifact predates this extension and therefore contains only the 1,600 direct imports described above; the updated format requires a fresh CI artifact. This remains useful evidence for staging and triage, but it is **not a complete transitive runtime graph**: runtime `LoadLibrary`, COM activation and other dynamically discovered dependencies may not appear. Zero unresolved direct or delay-load imports does not prove licensing compatibility, completeness of the runtime dependency graph or successful playback. Neither file maps every plugin to its exact licence/source revision, so per-file legal review is still required. The package remains a candidate, not approved for redistribution.

## 3. Non-negotiable release blockers

1. Freeze a candidate package. Generate the final installer and portable ZIP from one commit. Produce a machine-readable manifest containing every EXE, DLL, Qt plugin, VLC plugin, codec library, version, SHA-256, source URL and licence.
2. Map plugin dependencies. For each VLC plugin, record direct and transitive dependencies, copyright holder, exact licence file, source archive/revision, build flags and redistribution conditions. Review plugin dependencies, not only top-level DLL names.
3. Confirm the proprietary distribution route. Original Infinity Player materials remain under the proprietary notice. For the selected Qt, libVLC, VLC plugins, FFmpeg, yt-dlp, Deno and MSVC components, document each exact licence and satisfy their notices, corresponding-source, relinking, redistribution and recipient-rights obligations. Do not apply the project notice to third-party components or restrict rights granted by their licences.
4. Rebuild a minimal runtime. Do not copy the complete VLC plugin folder. Establish a playback-tested allowlist for the codecs/features actually shipped, then repeat the dependency and licence scan against the new candidate package.
5. Resolve yt-dlp's binary obligations. Verify the pinned 2026.12.06 tag and binary, retain all bundled notices, locate and archive the corresponding source and confirm the chosen distribution arrangement is compatible with Infinity Player's licence.
6. Complete Qt / MSVC compliance. Archive Qt's exact SBOM and licence texts, source or compliant offers, replacement/relinking instructions, and end-user installation information. Verify every MSVC runtime item against the applicable REDIST list.
7. Obtain patent review. Check AVC/H.264, HEVC/H.265, AAC and other enabled codecs in every country where the app will be offered. Obtain specialist advice; successful playback or open-source copyright licensing does not resolve patent rights.
8. Sign off the exact build. Attach the approved dependency manifest, notices, source/relink package, patent/licensing decision and reviewer/date to the release record. Only then enable artifact upload and public release.

## 4. Current decision

- The current all-VLC-plugins candidate is NOT approved for public binary redistribution under the current package configuration; a separate legal review must establish how GPL/LGPL components and their obligations apply to the combined distribution.
- ALLOW_NATIVE_TEST_ARTIFACTS must remain disabled for public distribution; test artifacts must not be described as cleared releases.
- Code signing is a separate trust/integrity control. It does not cure any copyright, copyleft, source-offer or patent issue.
- The current release gate remains BLOCKED. Engineering has established the major risks, but the exact package inventory, plugin allowlist, legal decisions and territory-specific patent clearance are still outstanding.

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


## Post-merge audit snapshot and player-only candidate — 2026-12-25

The latest pre-allowlist post-merge CI was [Native Windows CI #763](https://github.com/avinashnewdev/Infinity-Player/actions/runs/51519900883). Its non-binary artifact is `InfinityPlayer-Dependency-Licensing-Audit` (artifact ID `17741953019`, archive SHA-256 `7a3a7229190184efe948359fe6945cbafcab4c5579aab20da3a72f57ff91cad1`). That snapshot contains 385 runtime records, including 360 VLC plugin DLLs; the PE audit covers 362 modules (360 plugins plus libVLC core), records 1,600 direct imports, zero unresolved direct imports and zero PE delay-load entries in that particular package. The audit still does not capture runtime `LoadLibrary` or COM activation, and zero unresolved imports is not legal or functional clearance.

A new explicit candidate file, `VLC-PLUGIN-ALLOWLIST.json`, selects 132 player-oriented VLC plugin DLLs and omits the standalone x264/x265 encoder plugins, muxers and stream-output plugins. The new `Install-VlcPluginAllowlist.ps1` validates every listed source file, refuses a non-empty destination (to prevent stale/unapproved DLLs), copies only the listed category/file pairs and emits `VLC-PLUGIN-ALLOWLIST-MANIFEST.json` with each copied file's version and SHA-256. The manifest is explicitly marked `CANDIDATE_NOT_APPROVED` and `releaseApproval=false`.

This is a technical packaging candidate, not an approved minimal redistribution set: the selected `libavcodec` and other plugin DLLs still require exact upstream component/build-flag/source/licence review and transitive dependency checks. The next CI result must prove HLS/HEVC smoke tests and installer/portable launch still work with this smaller set. Do not publish or distribute any binary until all release-clearance items are signed off.
