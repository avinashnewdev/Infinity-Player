# VLC 3.0.24 plugin allowlist — engineering candidate

This file defines a playback-focused VLC plugin staging candidate for Infinity Player. It is deliberately separate from legal release clearance.

## What it does

- Keeps native file/network access, HLS/RTSP input, common audio/video decoders, audio processing, subtitle rendering, video output/chroma/filter and spectrum visualization.
- Excludes the x264/x265 encoder plugins and VLC mux/stream-output/GUI/online discovery groups that the current player UI does not expose.
- Keeps libavcodec_plugin.dll for broad media decoding. Its exact FFmpeg build flags, linked components, source and redistribution obligations are not cleared.
- Keeps the FAAD plugin excluded until there is a demonstrated need independent of the included FFmpeg decoder and its licence is reviewed.
- Includes dummy audio/video outputs only for CI smoke tests. The packaging stage runs again without test-only plugins before the installer and portable ZIP are made.

## Validation required

The Windows workflow must stage this list, run its HLS/AAC, alternate-audio HLS, HEVC Main/Main10, MP3, FLAC, WAV and MP4 smoke tests, and then restage production-only plugins. Any missing decoder/demux/output module must be added only after the failure is understood and recorded.

## Important release boundary

The JSON allowlist and generated staging report are not a legal opinion, a licence grant, or permission to redistribute. In particular:

- The exact VLC 3.0.24 plugin source revisions and licences must be mapped one DLL at a time.
- libavcodec_plugin.dll requires review of the exact FFmpeg build configuration and dependencies.
- Qt, libVLC, yt-dlp, Deno, MSVC runtime and all codec copyright/patent obligations remain governed by RELEASE-CLEARANCE.md.
- Direct and delay-load PE imports do not reveal every dynamic LoadLibrary or COM dependency.
- Public installer/portable publication remains blocked until the release clearance checklist is signed off.

Do not interpret allowlist here as approved for release; it is a technical candidate used to reduce and test the runtime footprint.

The VLC libraries are staged under the separate application directory `vlc-plugins/` (not Qt's `plugins/` directory). This prevents VLC allowlist cleanup from deleting Qt platform/image-format plugins required to launch the Widgets application.
