# Deno JavaScript runtime notice

Infinity Player includes the standalone Deno x64 Windows runtime as a separate executable because current yt-dlp YouTube extraction may require a supported JavaScript runtime.

- Upstream: https://github.com/denoland/deno
- Pinned version: 2.9.9
- Official release: https://github.com/denoland/deno/releases/tag/v2.9.9
- Binary archive: https://github.com/denoland/deno/releases/download/v2.9.9/deno-x86_64-pc-windows-msvc.zip
- The build downloads the upstream SHA-256 sidecar and verifies the archive before extracting `deno.exe`.
- The package includes the upstream MIT licence text as `deno-LICENSE.md`.

Deno is a separate runtime process used by yt-dlp. It is not linked into Infinity Player. Review the Deno licence and exact release source before redistribution. The overall Windows package remains test-only pending the complete third-party and codec licensing audit.
