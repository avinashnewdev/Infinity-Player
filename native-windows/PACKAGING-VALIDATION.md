# Native Windows packaging validation

This CI validation includes the portable ZIP and Inno Setup installer steps.

Expected build outputs:
- `InfinityPlayer-portable-x64.zip`
- `InfinityPlayer-Setup-x64.exe`
- Deployed runtime directory containing the native executable, Qt dependencies, libVLC DLLs and VLC plugins

A successful workflow validates compilation and package creation only. It does not validate installation on a clean Windows 11 machine, hardware HEVC decoding, or IPTV/HLS audio behaviour.
