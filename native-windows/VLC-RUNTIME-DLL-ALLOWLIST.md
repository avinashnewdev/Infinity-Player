# VLC root runtime DLL allowlist — engineering candidate

The native application uses VLC's dynamically linked libVLC runtime. This file limits the top-level runtime copy to the four files needed by the current candidate:

- libvlc.dll and libvlccore.dll — VLC runtime core.
- D3Dcompiler_47.dll — retained for Direct3D hardware decode support.
- opengl32sw.dll — retained for the software OpenGL fallback.

The legacy axvlc.dll ActiveX/COM control is excluded because this native Qt application does not use the ActiveX or browser integration.

This is an engineering candidate only. It does not clear licensing, redistribution, patent or transitive runtime dependency obligations.
