# Qt runtime deployment pruning review — CI #975

**Status: SOURCE FIX PREPARED — CI AND CLEAN-WINDOWS VALIDATION PENDING**  
**Source:** CI #975 artifact `18390007893`, `DEPENDENCY-MANIFEST.json` (SHA-256 `fbe246859f52dca5039162a85a02f4c363e46acc286ee68ee7e714c20a30443d`)  
**Runtime directory:** `Release`

This report identifies deployment candidates that should be reviewed before freezing the installer and portable ZIP. Presence in the manifest alone does not prove a file is unnecessary. Do not remove a Qt DLL/plugin until the app's module use, plugin discovery paths and clean-machine launch/playback are revalidated.

## Measured findings

| Finding | Count | Bytes | MiB | What needs review |
|---|---:|---:|---:|---|
| Qt6-labelled runtime files | 93 | — | — | Confirm each deployed file belongs in the native application runtime |
| Qt DLLs with a debug-style `d.dll` suffix | 43 | 39,132,376 | 37.32 | Explain why debug-suffixed plugins are present in a Release runtime; exclude only after verifying active plugin paths and smoke tests |
| Qt Designer / Help / QML lint, language-server, tooling / SQL driver plugin paths | 40 | 24,272,704 | 23.15 | Check whether any of these plugin families are loaded or needed by app functionality; if not, remove via deployment rules |
| Exact duplicate Qt plugin files by basename, size and SHA-256 across root and `plugins/` trees | 13 pairs | 3,278,568 duplicated bytes | 3.13 | Resolve the expected Qt plugin search path and retain only the canonical copy after a clean install/portable smoke |
| Entire Release runtime directory | 242 | 303,516,501 | 289.46 | Regenerate manifest after pruning and compare the final installer and portable archive independently |

The 13 byte-identical pairs occur under parallel root-level and `plugins/` paths for generic, icon engine, image format, multimedia, network information, platform, style and TLS plugin families. Their matching hashes demonstrate byte-identical copies in this particular CI output; this does not alone prove the application never searches both locations.

The 40 tooling-category entries are located beneath `plugins/designer/`, `plugins/help/`, `plugins/qmllint/`, `plugins/qmlls/`, `plugins/qmltooling/` and `plugins/sqldrivers/`. The 43 debug-style files are identified by a filename ending in `d.dll`.

## Source-level mitigation prepared

`native-windows/scripts/build-windows.ps1` no longer copies the entire `$QtRoot/plugins` SDK tree into the app-local plugin directory. It now clears the legacy root-level Qt plugin-category folders and the app-local `plugins/` directory from a prior deployment, then asks `windeployqt --release --no-translations --plugindir <app>\\plugins` to place the Release executable's detected runtime plugins in the same app-local directory configured by `QT_PLUGIN_PATH`. It verifies `plugins/platforms/qwindows.dll` after deployment. This is intended to prevent the extra debug/tooling plugin families and byte-identical duplicates observed in CI #975 from being bulk-copied. Qt 6.8's Windows deployment documentation describes `windeployqt` scanning the executable for Qt dependencies and supports `--plugindir` to select the destination: https://doc.qt.io/qt-6.8/windows-deployment.html.

This change is source-level only until the workflow and clean Windows 11 tests run. The next dependency manifest must confirm that debug-suffixed Qt files, Designer/Help/QML tooling/SQL driver plugins and duplicate path copies have disappeared while platform, image, TLS, Multimedia and network workflows continue to work. If `windeployqt` still deploys an unneeded plugin family, add a separately reviewed explicit exclusion only after validating application use.

## Required safe cleanup sequence

1. Inspect the build and Qt deployment commands that populate the `Release` directory; identify whether files come from windeployqt, separate plugin-copy steps or the Qt SDK tree.
2. Confirm the app's actual dynamic Qt module imports and configured Qt plugin path. Search source for QML, SQL, Designer, Help and network-information features before pruning those plugin categories.
3. Update deployment rules on a feature branch, removing only files shown to be unnecessary. Keep Qt platform, image, TLS and Multimedia backend plugins required by the app.
4. Build Release, then re-run native startup, local audio/video, online HTTPS/EPG, artwork formats, installer install/launch/uninstall and portable launch smoke tests.
5. On a clean Windows 11 machine, validate that no developer SDK is required and that plugin discovery still works.
6. Regenerate the full runtime manifest and SHA-256 values. Reconcile both final installer and portable package contents independently. Preserve before/after file counts and byte totals.

## Related evidence

- [CI #975](https://github.com/avinashnewdev/Infinity-Player/actions/runs/53110621814)
- [CI #975 audit reconciliation](NATIVE-CI975-AUDIT-RECONCILIATION.md)
- [Draft SPDX file](NATIVE-DEPENDENCY-SBOM-DRAFT.spdx.json)
- [VLC per-DLL candidate hash/licensing map](VLC-DLL-LICENSE-MAPPING-DRAFT.json)

## Release decision

This is an engineering-pruning review, not a legal conclusion. The current Qt/VLC/FFmpeg licensing path, source/notice/relink obligations and codec patent review remain separate. Do not publish binaries until both the runtime set and legal package are reviewed.
