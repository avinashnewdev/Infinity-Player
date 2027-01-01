# Native Windows distribution — licensing obligations draft

**Status: DRAFT — LEGAL REVIEW PENDING — RELEASE BLOCKED**

Date: 2027-01-01  
Scope: Infinity Player native Windows installer and portable ZIP, based on native-windows commit `f7116a1b7c05bf8486e438fe4cb49f55182fd5f0` and CI #948.  
This is an engineering checklist, not legal advice or a legal opinion.

## Frozen package evidence still required

CI #948 built the Release executable and installer, exercised install/launch/uninstall, extracted/launched the portable ZIP, and uploaded a 44,307-byte non-binary dependency-audit artifact (ID `18377002165`). The binary installer and ZIP were not published as Actions artifacts. The current SBOM and DLL map are therefore drafts, not hash-complete manifests of a frozen deliverable.

Before distribution, obtain the exact installer and ZIP from a controlled release build, enumerate every EXE/DLL/plugin/JAR/notice/source archive, and record SHA-256, byte size, product/file version, upstream source URL/revision, licence, copyright, direct/delay-load/runtime dependencies and package inclusion reason. Preserve the build logs and compare both package formats against the same allowlist.

## Qt 6.8.3

The native build requests Widgets, Network, Concurrent, Gui and Multimedia. Determine the applicable commercial or open-source licence for every deployed Qt module, platform plugin, multimedia backend and Qt third-party component. Where LGPL terms are used, confirm the actual dynamic-linking arrangement, unmodified/relinkable library availability, corresponding source or compliant written offer, licence copies, installation/replacement information and end-user rights. Identify any GPL-only module or plugin and do not bundle it into a proprietary distribution without a compatible route. Include Qt Multimedia and its FFmpeg backend in the file-level SBOM and notices.

## libVLC 3.0.24 and VLC plugins

Review libVLC core separately from every VLC plugin DLL. The upstream audit identifies libVLC's LGPL basis, but that does not establish a uniform licence for the 138 playback-focused plugin candidates. Map each retained DLL to exact upstream module/source revision, build flags, copyright, licence text, linked libraries, dynamic dependencies and redistribution terms. Check every dependency, not only the top-level plugin name. Keep x264, x265 and FAAD excluded unless a separately reviewed compatible route is documented. The two dummy output plugins are CI-only and must not appear in the installer or portable ZIP.

## FFmpeg and codec components

Identify the exact FFmpeg/libavcodec build and configuration, all linked libraries, enabled GPL options and Qt Multimedia's FFmpeg plugin/runtime. The upstream FFmpeg project has LGPL/GPL build variants; the exact build determines obligations. A codec being decodable by VLC does not identify its legal permissions. Separately evaluate H.264/AVC, HEVC/H.265 and AAC patent pool/territory/product-coverage issues with qualified counsel or the relevant licensing programme. Copyright permission is not patent clearance.

## yt-dlp 2026.12.06

The repository audit records the packaged Windows executable as containing GPLv3-or-later PyInstaller/bundled components even though the upstream source project identifies its source licence as Unlicense. Verify the exact binary and upstream tag, retain all bundled third-party notices, obtain and archive the corresponding complete source for the distributed executable, satisfy applicable GPLv3 source/access and licence-copy obligations, and review recipient rights and installation restrictions. Launching yt-dlp as a separate process is not a blanket compliance exemption.

## Deno 2.9.9

Retain the exact MIT licence and copyright notice for the pinned Deno release. Confirm the packaged binary and hash correspond to the pinned upstream version and retain bundled third-party notices, if any.

## Microsoft Visual C++ Redistributable

Record the exact redistributable/bootstrapper and runtime DLL versions. Verify each redistributed file against the applicable Visual Studio licence and REDIST list. A Microsoft Authenticode signature confirms publisher/integrity; it does not independently establish that the app's redistribution is permitted.

## Infinity Player proprietary notice boundary

The application's own code may remain under its chosen proprietary terms only while those terms do not override rights granted by third-party licences. Keep third-party notices, source/relink offers, attribution and recipient rights separate. Do not mark a complete mixed package proprietary-only unless each bundled component's obligations are satisfied.

## Authenticode and public delivery

Signing is an independent integrity/publisher-identity measure. It does not cure missing licence notices, source offers, incompatible GPL components or codec patent obligations. CI #948 skipped signing and public binary artifact uploads. Keep `ENABLE_NATIVE_CODE_SIGNING` and `ALLOW_NATIVE_TEST_ARTIFACTS` disabled until a valid certificate is configured and legal/release approvals are recorded.

## Required sign-offs

- [ ] Exact installer and portable ZIP frozen from one commit; final per-file SPDX/SBOM generated.
- [ ] Per-DLL source, version, hash, licence, copyright and complete dependency closure reviewed.
- [ ] Qt LGPL/GPL/commercial route and Qt Multimedia backend obligations reviewed.
- [ ] libVLC, every VLC plugin, FFmpeg build options and third-party notices reviewed.
- [ ] yt-dlp executable GPLv3+ compliance and corresponding-source delivery reviewed.
- [ ] Deno/Microsoft runtime notices and redistribution conditions verified.
- [ ] AVC/H.264, HEVC/H.265, AAC and other codec patent exposure assessed for each distribution territory.
- [ ] Qualified legal reviewer signs and dates the exact build's clearance record.
- [ ] Valid Authenticode certificate configured and signature checks passed, if signing is required.
- [ ] Only then enable public installer/portable artifact publication.

## Evidence and project records

- CI #948: https://github.com/avinashnewdev/Infinity-Player/actions/runs/53077654462
- Existing engineering audit: [LICENSING-AUDIT.md](LICENSING-AUDIT.md)
- Draft SPDX inventory: [NATIVE-DEPENDENCY-SBOM-DRAFT.spdx.json](NATIVE-DEPENDENCY-SBOM-DRAFT.spdx.json)
- Draft per-DLL map: [VLC-DLL-LICENSE-MAPPING-DRAFT.json](VLC-DLL-LICENSE-MAPPING-DRAFT.json)
