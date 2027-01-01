# Native Windows release clearance gate

**Status: BLOCKED — internal CI validation only. Do not publish or distribute the installer or portable ZIP.**

This document is a release checklist, not a legal opinion. The current CI job deliberately keeps artifact uploads disabled unless the repository variable `ALLOW_NATIVE_TEST_ARTIFACTS` is explicitly enabled. Keep it disabled until every applicable item below has been reviewed and recorded. See LICENSING-AUDIT.md and NATIVE-CI975-AUDIT-RECONCILIATION.md for the evidence-based engineering review, latest CI #975 hash/import evidence and current blockers.

The Windows CI generates a separate non-binary dependency-audit artifact with DLL/plugin paths, sizes, file versions and SHA-256 hashes, a dumpbin direct-import map, delay-load map, VLC plugin staging/allowlist output and notices. PR #60's 138-production-plugin/four-root-DLL candidate was merged to native-windows as 3101dbefeb9f0faeb6d75198d5aae6a8b3a92fd2. Post-merge run [#929](https://github.com/avinashnewdev/Infinity-Player/actions/runs/52953830919) passed. PR #63's .txt path-ignore change passed [#931](https://github.com/avinashnewdev/Infinity-Player/actions/runs/52954744782) and merged as 54de392d69b314d8229f34a597423c2aea377367. Native Windows CI [#948](https://github.com/avinashnewdev/Infinity-Player/actions/runs/53077654462) completed successfully on PR #64 merge commit f7116a1b7c05bf8486e438fe4cb49f55182fd5f0. It passed the Release build, 14/14 CTest targets, CodeQL and SARIF review, all 346 source-feature contracts, synthetic HLS/alternate-audio/HEVC Main/Main10 and local MP3/FLAC/WAV/MP4-H.264-AAC playback smokes, dependency inventory, installer build/install/launch/uninstall and portable ZIP extraction/launch. The non-binary dependency audit artifact was uploaded (ID 18377002165; 44,307 bytes). Signing and installer/portable ZIP binary uploads were skipped. Physical Windows 11 hardware acceptance and legal clearance remain pending. Draft aggregate SBOM and per-DLL mapping are in NATIVE-DEPENDENCY-SBOM-DRAFT.spdx.json and VLC-DLL-LICENSE-MAPPING-DRAFT.json. The candidate uses two CI-only dummy outputs during synthetic smoke tests and removes them before package creation. Static import maps do not cover runtime LoadLibrary/COM dependencies, exact plugin source revisions, licences or patent rights. The repository is public, so generated audit artifacts are publicly readable, not private legal review.

## Required clearance

- [ ] **Qt 6.8.3:** confirm the exact Qt modules and plugins shipped, dynamic-linking compliance, corresponding source or written offer, license copies, relinking rights and installation information required by the selected LGPL/GPL terms. PR #64 adds the Multimedia module/QAudioSink plugin set; include its backend plugin DLLs in the exact package/SBOM review.
- [ ] **libVLC 3.0.24:** review the exact libVLC build, headers, import libraries and runtime terms. Do not assume that every VLC plugin has the same license.
- [ ] **VLC plugin DLLs:** produce a per-file inventory mapping every shipped plugin DLL to its upstream component, version, license, source location and obligations. The workflow now stages the 138-entry playback-focused engineering candidate under the separate application `vlc-plugins/` directory (leaving Qt's `plugins/` directory intact) from `VLC-PLUGIN-ALLOWLIST.json`; two dummy output plugins are temporary CI-only entries and are removed before the installer and portable ZIP are created. This candidate is not yet an approved legal redistribution allowlist. Each retained DLL still needs source/version/licence/obligation mapping and the final package manifest must be reviewed.
- [ ] **Codec plugins:** inspect the exact final allowlist and verify x264/x265/FAAD are absent as configured. Review libavcodec, every retained decoder/demux/access plugin, all transitive dependencies and actual build flags. Do not ship GPL or non-commercial-only components without a compatible licensing route and required compliance.
- [ ] **yt-dlp:** review the exact pinned Windows executable, bundled third-party licences, corresponding source availability and GPLv3+ obligations. Upstream says the PyInstaller executable includes GPLv3+ components even though yt-dlp's source project is Unlicense. Launching it as a separate process is not a blanket compliance exemption.
- [ ] **Deno:** retain the upstream MIT license and notice for the pinned runtime.
- [ ] **Microsoft Visual C++ runtime:** verify every redistributed runtime DLL and the bootstrapper against the applicable Visual Studio license terms and REDIST list. Authenticode verifies publisher/integrity, not redistribution permission.
- [ ] **Patent/territory review:** assess H.264/AAC/HEVC patent licensing and any other codec patent obligations in each intended distribution territory.
- [ ] **Proprietary notice boundary:** original Infinity Player source code remains proprietary. Keep the copyright and attribution notices. Do not apply the proprietary terms to third-party components or restrict rights granted by their licences; complete all applicable notices, corresponding-source, relinking, redistribution and codec patent obligations.
- [ ] **Final package audit:** regenerate the dependency manifest from the exact installer and portable ZIP, compare it with the approved allowlist, and retain the signed-off report.

## Optional Windows Authenticode signing

The CI workflow now supports signing the native player executable (before the portable ZIP is created) and the Inno Setup installer. Signing is allowed only on a trusted push to the `native-windows` branch; pull-request and other-branch jobs never receive the certificate secrets. It remains disabled unless the repository Actions variable `ENABLE_NATIVE_CODE_SIGNING` is set to `true`.

Configure these repository Actions values only after obtaining a valid code-signing certificate from a trusted CA:

- Secret `WINDOWS_CODESIGN_CERTIFICATE_BASE64`: Base64 encoding of the PFX/P12 certificate file.
- Secret `WINDOWS_CODESIGN_CERTIFICATE_PASSWORD`: the PFX password.
- Variable `ENABLE_NATIVE_CODE_SIGNING`: set to `true` to enable both signing and Authenticode verification steps.

Create the Base64 value locally in PowerShell with:
```powershell
[Convert]::ToBase64String([IO.File]::ReadAllBytes("C:\\path\\to\\codesign.pfx")) | Set-Clipboard
```

Never commit the PFX, its password, or a Base64 PFX value to Git. The workflow writes the decoded certificate only to the ephemeral runner temp directory, removes it after signing, and verifies the signed executable/installer with SignTool. A passing signature check does not clear third-party redistribution licences or codec patent obligations.

## Release rule

1. CI build and smoke-test success does not equal licensing approval.
2. Never turn on public artifact upload merely because the build passes.
3. After legal review, replace broad runtime copying with an approved, minimal plugin allowlist and regenerate all notices.
4. Keep the public release blocked until the allowlist, notices, source offers, redistribution rights and patent review are complete.


## Follow-up branch validation gate

PR #64 passed baseline CI #948. PR #65 documentation/SBOM work passed CI #951 and is merged as `aa88cafd986949330eae3d41e55b684e52820e23`. PR #66's `feature/native-stereo-balance` source head `e12d9827c69efe1b5b10fd4b69c9a28219a90e9b` passed full Native Windows CI #975: Qt/MSVC Release build, CTest 14/14, CodeQL 0 findings, all 361 source contracts, synthetic HLS/HEVC/VLC playback smoke tests, dependency inventory, installer build/install/launch/uninstall and portable extraction/launch. PR #66 was merged into `native-windows` as `4876911e6288ea6c4a824d502c8e27ef08b6b895`. Latest audit artifact is #18390007893. Authenticode signing and binary uploads were skipped. This release gate therefore remains BLOCKED until per-file legal review, exact package/SBOM hash reconciliation, codec-patent review, physical Windows 11 acceptance and trusted signing are complete.
