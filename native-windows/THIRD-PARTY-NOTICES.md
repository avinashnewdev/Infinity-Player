# Third-party notices and redistribution audit

**Status: NOT CLEARED FOR PUBLIC BINARY REDISTRIBUTION.** This document is an engineering compliance checklist, not legal advice. The MIT Infinity Player licence covers only original project material; it does not replace or remove rights and obligations granted by third-party licences.

## Components identified in the current Windows CI build

For a consolidated review of upstream evidence, licence compatibility choices and exact release gates, see LICENSING-AUDIT.md.

| Component | Build version / use | Licence position | Current compliance state |
|---|---|---|---|
| Qt | Qt 6.8.3, Widgets + Network, dynamic DLL deployment | Qt 6 open-source distribution offers LGPLv3 for eligible modules and GPLv3 for some modules. Exact module notices from the installed Qt package must be archived. | Not cleared: installer currently lacks a complete Qt licence/source/relink package and user relinking/install instructions. |
| libVLC | VideoLAN VLC 3.0.24 SDK/runtime, dynamic libvlc.dll | VideoLAN states libVLC is LGPLv2-or-later. | Not cleared: exact binary and corresponding source package/notices must be supplied. |
| VLC plugins | Current workflow copies the entire VLC plugins directory | Some VLC modules are GPLv2. VideoLAN explicitly warns that GPL modules can require the combined result to be GPLv2-compatible. | HIGH RISK: plugin-by-plugin licence inventory has not been completed. Do not ship the current all-plugins package until the applicable GPL/source and notice obligations have been reviewed and approved. |
| FFmpeg and codec dependencies | Bundled indirectly through VLC plugins | Licences vary by enabled configuration and codec. | Not cleared: inventory actual DLLs/plugins and their corresponding source and licence texts. |
| Media codecs / patents | H.264, HEVC/H.265 and other formats may be enabled by the VLC build | Copyright licence compliance does not grant patent rights. Patent exposure depends on codec, implementation, distribution territory and use. | Not cleared: obtain jurisdiction-specific patent review before commercial distribution. |

## Findings from the generated Windows runtime manifest

The uploaded CI test artifact for source snapshot c4f856a570b2f3b376e1b768739502bf4398c857 contains 383 runtime files, including 360 VLC plugin DLLs. The plugin inventory explicitly includes:

- plugins/codec/libx264_plugin.dll
- plugins/codec/libx26410b_plugin.dll
- plugins/codec/libx265_plugin.dll
- plugins/codec/libfaad_plugin.dll
- plugins/codec/libavcodec_plugin.dll

The upstream x264 project offers GPL licensing (and a separate commercial licence); x265 is offered under GPLv2 with a separate commercial licence; FAAD2 states that non-GPL use is forbidden unless a separate commercial licence is obtained. VideoLAN separately warns that GPLv2 VLC modules can require the combined application to be GPLv2-compatible.

**Result:** the current all-plugins test package must be treated as test-only and must not be publicly redistributed under the current package configuration. Before any native binary release, remove unneeded GPL-only plugins and re-check the remaining VLC/FFmpeg dependency graph, satisfy all applicable GPL/LGPL obligations, or obtain the relevant commercial licences and legal approval. The presence of libx264/libx265 encoder plugins is not required to decode H.264/HEVC playback; decoder capability must be tested separately after the minimal plugin set is chosen.

Sources:
- VideoLAN x264 licensing: https://videolang.net/developers/x264.html
- x265 licensing and commercial option: https://github.com/videolan/x265/blob/master/doc/reST/introduction.rst
- FAAD2 COPYING notice: https://fossies.org/linux/faad2/COPYING
- VideoLAN libVLC/GPL module warning: https://docs.videolan.me/vlc-user/desktop/3.0/en/support/faq/legalconcerns.html

## Required actions before release

1. Freeze the exact binary set. Record SHA-256 hashes and versions of every DLL, Qt plugin, VLC plugin and codec library included in the installer and portable ZIP.
2. Qt compliance. Archive the exact Qt 6.8.3 module licence texts and third-party notices from the installed Qt package. Provide the complete corresponding source for the exact Qt libraries (including modifications), or a compliant written offer. Provide a practical mechanism for replacing/relinking the dynamic Qt libraries and instructions for running the relinked application on Windows. Do not use GPL-only Qt modules unless the application is distributed under a compatible licence or a commercial Qt licence is obtained.
3. libVLC compliance. Include the LGPL text, the exact corresponding VLC source archive/revision and build configuration, any local modifications, and required notices. Preserve dynamic linking and allow replacement of the LGPL library.
4. VLC plugin inventory. Inspect every shipped plugin and its dependencies against the VLC 3.0.24 source tree. Identify every shipped plugin and dependency; satisfy the relevant GPL/LGPL obligations or remove components that cannot be cleared for the intended package. Rebuild the package and repeat the inventory after any plugin change.
5. FFmpeg/codec inventory. Record each enabled codec/library, its licence, build flags and source offer. Check whether GPL components are enabled.
6. Patent review. Obtain advice for H.264/HEVC and any other patent-encumbered codec in each target market. A successful playback test is not a patent clearance.
7. MIT licence boundary. Keep third-party notices beside the installer and portable package. Do not apply the project MIT notice as a substitute for third-party GPL/LGPL obligations, source availability, relinking requirements or codec patent review.

## Official references

- Qt 6.8 licensing: https://doc.qt.io/qt-6.8/licensing.html
- Qt LGPL obligations: https://www.qt.io/development/open-source-lgpl-obligations
- VideoLAN legal concerns (libVLC LGPL and GPL module warning): https://docs.videolan.me/vlc-user/desktop/3.0/en/support/faq/legalconcerns.html
- VLC 3.0 source branch and licence files: https://github.com/videolan/vlc-3.0 (see COPYING, COPYING.LIB, and modules/)

## Current build-specific finding

The current GitHub Actions workflow downloads VLC 3.0.24, verifies its archive SHA-256, deploys libvlc.dll and copies the complete VLC plugins directory. It deploys Qt DLLs with windeployqt. The workflow proves build/package creation, not licence compliance. No binary release should be labelled legally cleared until the exact shipped DLL/plugin manifest and required source/notices are attached.


## Additional separately launched YouTube resolver

The Windows package now includes `yt-dlp.exe` release 2026.12.06 as a separate process, pinned by SHA-256 and accompanied by upstream `LICENSE` and `THIRD_PARTY_LICENSES.txt` files. The upstream project states that its source tree is Unlicense, but its PyInstaller-bundled executable includes GPLv3+ code and the bundled executable is GPLv3+. Confirm the exact 2026.12.06 tag and binary because the current upstream README is not a substitute for the pinned release's own materials. The resolver is not linked into the Qt/libVLC application; this is not a legal determination that the aggregate installer is cleared for redistribution under its separate component licences. Review the exact upstream binary, notices, corresponding source availability and distribution obligations before any public release. See `YT-DLP-NOTICE.md` in the source tree and package.


## Deno JavaScript runtime

The package also includes the standalone Deno 2.9.9 x64 Windows runtime as a separate executable to satisfy yt-dlp's JavaScript runtime requirement for current YouTube extraction. The workflow downloads the official Deno release archive and its SHA-256 sidecar, verifies the archive, and includes the upstream MIT `LICENSE.md` as `deno-LICENSE.md`. Source: https://github.com/denoland/deno/tree/v2.9.9. See `DENO-NOTICE.md` in the source and package. Deno is not linked into Infinity Player; the overall package remains test-only until the full dependency audit is cleared.


## Microsoft Visual C++ runtime

The Windows workflow invokes `windeployqt --compiler-runtime` to deploy the MSVC runtime DLLs required by the native executable. Microsoft states that redistribution of Visual C++ runtime packages and individual binaries is limited to licensed Visual Studio users and is subject to the applicable Microsoft Software License Terms and REDIST list. Verify the exact runtime files against the Visual Studio 2022 license terms before public distribution. Official guidance: https://learn.microsoft.com/en-us/cpp/windows/redistributing-visual-cpp-files


## Microsoft Visual C++ Redistributable prerequisite

The installer includes the official Microsoft-signed x64 Visual C++ Redistributable bootstrapper and installs it silently only when the x64 runtime registry key is not already present. The build verifies the Authenticode signature and Microsoft signer before packaging. The portable package also includes the bootstrapper; users of the portable build must install it if their Windows system does not already have the supported Visual C++ runtime.

Redistribution is subject to the applicable Visual Studio license terms and Microsoft REDIST list. Review the exact terms for the build toolchain before public distribution. Official guidance: https://learn.microsoft.com/en-us/cpp/windows/redistributing-visual-cpp-files
