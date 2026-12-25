# Native Windows release clearance gate

**Status: BLOCKED — internal CI validation only. Do not publish or distribute the installer or portable ZIP.**

This document is a release checklist, not a legal opinion. The current CI job deliberately keeps artifact uploads disabled unless the repository variable `ALLOW_NATIVE_TEST_ARTIFACTS` is explicitly enabled. Keep it disabled until every applicable item below has been reviewed and recorded. See LICENSING-AUDIT.md for the evidence-based engineering review and current blockers.

The Windows CI uploads a separate 14-day, non-binary dependency-audit artifact containing the generated DLL/plugin path, size, file-version and SHA-256 manifest, a `dumpbin /DEPENDENTS` direct-import map, a separate `dumpbin /IMPORTS` delay-load map and licensing notices. Run #716 predates the delay-load extension; the next CI artifact is required to validate the new fields. The latest successful post-merge snapshot is [Native Windows CI #716](https://github.com/avinashnewdev/Infinity-Player/actions/runs/51067717937), artifact ID `17552665751`, archive SHA-256 `fe11372507715cded335f45b1ab1fbfe3fe3fb55f17a92fb79dfc7db1a925d91`: 385 runtime records (381 DLLs, 2 EXEs and 2 JARs), including 360 VLC plugin DLLs. The import map covers those 360 plugins plus the two libVLC core DLLs, with 1,600 direct PE imports and zero unresolved direct imports. This is not a complete transitive dependency graph or licence clearance. The artifact contains no application installer or portable ZIP. The repository is public, so treat the artifact as publicly readable, not as a private legal review. See LICENSING-AUDIT.md for the full snapshot and limits.

## Required clearance

- [ ] **Qt 6.8.3:** confirm the exact Qt modules and plugins shipped, dynamic-linking compliance, corresponding source or written offer, license copies, relinking rights and installation information required by the selected LGPL/GPL terms.
- [ ] **libVLC 3.0.24:** review the exact libVLC build, headers, import libraries and runtime terms. Do not assume that every VLC plugin has the same license.
- [ ] **VLC plugin DLLs:** produce a per-file inventory mapping every shipped plugin DLL to its upstream component, version, license, source location and obligations. The current workflow copies the complete upstream `plugins` directory; whose third-party redistribution obligations are not yet cleared.
- [ ] **Codec plugins:** specifically review x264, x265, FAAD2 and every libavcodec/demux/access plugin actually included. Do not ship GPL or non-commercial-only components in a package without a compatible licensing route and required compliance.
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


## Candidate plugin-set engineering change (2026-12-25)

The workflow now stages the 132 entries in `VLC-PLUGIN-ALLOWLIST.json` through `scripts/Install-VlcPluginAllowlist.ps1` instead of copying the complete upstream VLC plugin directory. The script emits `VLC-PLUGIN-ALLOWLIST-MANIFEST.json` with hashes and file versions, and refuses to reuse a non-empty plugin destination. This candidate intentionally excludes standalone x264/x265 encoders, muxers and stream-output modules to reduce player runtime scope.

**This does not close any legal checkbox above.** The candidate remains unapproved, still needs HLS/HEVC and broad codec playback validation, a per-file licence/source/dependency map, Qt/libVLC/FFmpeg/yt-dlp/MSVC compliance review and territory-specific codec patent advice. Public package upload and signing remain disabled.
