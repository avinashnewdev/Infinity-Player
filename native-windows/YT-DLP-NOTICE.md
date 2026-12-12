# yt-dlp runtime notice

Infinity Player launches the separately distributed `yt-dlp.exe` helper as an external process to resolve supported YouTube video URLs into temporary direct media stream URLs. It is not linked into the Infinity Player executable and no browser/WebView is embedded.

- Upstream project: https://github.com/yt-dlp/yt-dlp
- Pinned release: 2026.12.06
- Official binary: https://github.com/yt-dlp/yt-dlp/releases/download/2026.12.06/yt-dlp.exe
- SHA-256: `ac8abef21e2c2a6a341cff7969b05497aad40390b22beb5ab1bd1cdcf8792df5`
- Source tag: https://github.com/yt-dlp/yt-dlp/tree/2026.12.06
- The build package contains the upstream `LICENSE` and `THIRD_PARTY_LICENSES.txt` alongside the helper.

The upstream project states that its PyInstaller-bundled executables include third-party components under multiple licences, including GPLv3+ components. The helper is a separate executable; this notice does not make a legal determination about the distribution of the complete package. The overall Infinity Player binary remains test-only until all Qt, libVLC, VLC plugin, codec, helper and patent obligations have been reviewed and cleared. Do not remove the helper's notices or impose the proprietary Infinity Player terms on it.

YouTube playback depends on upstream extractor compatibility, video availability, region/age restrictions, network access and YouTube's service behaviour. This feature does not bypass sign-in, DRM, paywalls or access controls. Users must comply with YouTube's terms and applicable law. Private, members-only, age-restricted or otherwise gated videos may not play.
