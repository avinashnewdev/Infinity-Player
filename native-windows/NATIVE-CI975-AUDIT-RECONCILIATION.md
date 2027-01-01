# CI #975 dependency and release-evidence reconciliation

**Audit date:** 2027-01-01  
**Target branch:** `native-windows`  
**Tested source head:** `e12d9827c69efe1b5b10fd4b69c9a28219a90e9b`  
**Merged commit:** `4876911e6288ea6c4a824d502c8e27ef08b6b895`  
**Decision:** engineering evidence refreshed; release remains **BLOCKED**.

## CI artifact identity

- Workflow: [Native Windows CI #975](https://github.com/avinashnewdev/Infinity-Player/actions/runs/53110621814)
- Artifact: `InfinityPlayer-Dependency-Licensing-Audit`, ID `18390007893`
- Archive: 45,320 bytes; SHA-256 `f20b78073d5a54a1616ee2a827952bb558f2019793489b0f14420312954f0c18`
- Artifact expiry reported by GitHub: 2027-01-15.
- The archive contains the runtime dependency manifest, VLC plugin allowlist report, VLC PE dependency map, root-DLL allowlist report, and generated licensing/clearance notes.

## Reconciled technical counts

| Evidence | CI #975 result |
|---|---:|
| Files in `DEPENDENCY-MANIFEST.json` | 242 |
| SHA-256 of that manifest file | `fbe246859f52dca5039162a85a02f4c363e46acc286ee68ee7e714c20a30443d` |
| VLC production plugin candidates staged | 138 |
| VLC root runtime DLL candidates | 4 |
| Total VLC candidate DLLs with recorded hashes | 142 |
| VLC plugin staging bytes | 56,316,800 |
| Root runtime DLL staging bytes | 28,025,976 |
| VLC plugin/core modules included in PE import analysis | 140 |
| Direct PE imports | 620 |
| Unresolved direct imports in that analysis | 0 |
| Delay-load imports in that analysis | 0 |

Allowlist hashes from this CI staging run:

- VLC plugin allowlist: `ee2f98529ac969a09d402700b5fa3c60a675e43fa81c17480d578e2f015e24ad`
- VLC root runtime allowlist: `62ede3d084a8eedd31d4a1caac1acdd6f4872d8b85a14492092fb530366d5be0`

## Qt runtime directory pruning finding

The 242-file manifest contains 93 Qt6-labelled files. It includes 43 debug-suffixed `d.dll` files (37.32 MiB), 40 files under Designer/Help/QML lint/language-server/tooling/SQL plugin categories (23.15 MiB), and 13 byte-identical duplicate plugin copies across root and `plugins/` trees (3.13 MiB duplicate bytes). The old build script ran `windeployqt` and then copied the complete Qt SDK `plugins` folder into the app-local plugin directory. A source-level correction now passes `--plugindir <app>\\plugins` to `windeployqt` and removes that bulk copy. CI and a fresh manifest must still verify the intended pruning and preserve required runtime plugins. Full details: `QT-RUNTIME-PRUNING-REVIEW.md`.

## Important scope limits and findings

1. The 242-entry manifest is an inventory of the CI `Release` runtime directory. It is **not** a hash of the installer or portable ZIP and is not a complete frozen release-package inventory; those deliverables need their own exact file lists and archive hashes.
2. All 142 candidate DLL hashes, byte sizes and reported file versions are now populated in `VLC-DLL-LICENSE-MAPPING-DRAFT.json`, using exact staged-path matching against the two CI #975 allowlist reports. These are exact for that CI staging run; they must be regenerated and reconciled against the final approved, signed release package after the allowlist is reduced/frozen.
3. PE import results cover direct and delay-load import tables for VLC plugin/core modules. They do not prove closure for runtime `LoadLibrary`, COM activation, plugin discovery, or other runtime-loaded dependencies.
4. The manifest lists 93 Qt6-labelled files, including Designer, QML tooling, SQL driver and debug-suffixed plugin families. The app's actual Qt module use and runtime needs must be compared with this list and unnecessary deployment candidates removed before release. This is a pruning review item, not a conclusion that every listed file is unused.
5. Hashes and PE imports do not identify exact upstream source modules/revisions, licence texts, copyright holders, source/relink obligations, or codec patent permissions. Those fields remain `NOASSERTION`/unresolved until reviewed by the appropriate rights holders or qualified counsel.
6. This artifact is evidence for engineering review only. It is not legal clearance and does not authorize redistribution.

## Acceptance harness count correction

The new `scripts/Compare-NativeUiParityScreenshots.ps1` can compare matching reference/native PNG pairs and emit changed-pixel/mean-error metrics, but it requires screenshots captured on the target Windows desktop and does not align window dimensions automatically. No such screenshots have yet been supplied or compared.

The current `scripts/Invoke-Windows11Acceptance.ps1` defines **39 unique check IDs**. The engineering audit and README previously described 38 checks in one sentence; this is a documentation mismatch, not a missing 39th check. The script is still interactive and has **not** been run on the target Windows 11 PC. It records manual Pass/Fail/Skip results; it does not automatically perform pixel comparison with the original HTML.

## Remaining release gates

- Capture and compare reference/native screenshots at matching sizes for all 17 UI/workflow areas, including responsive, hover, Settings/Profile, IPTV/EPG and mini-player states.
- Run the 39-check interactive acceptance on the actual Windows 11 PC, including real audio endpoints, provider feeds, YouTube DASH/captions, HEVC hardware decode and long-session stability.
- Reduce and freeze the runtime dependency set, then regenerate the complete app/runtime/installer/portable inventory and SHA-256 values.
- Complete per-file source/licence/notice mapping, Qt LGPL/GPL compliance, libVLC/VLC plugin obligations, FFmpeg/yt-dlp/Deno/MSVC review and H.264/HEVC/AAC patent-territory review.
- Obtain a trusted Authenticode certificate, sign the executable and installer, verify signatures, and only then consider public release.

**Do not enable public installer/portable uploads or publish a GitHub Release while any legal, patent, package-hash, acceptance or signing gate is open.**
