# Native Windows media test matrix

This matrix separates automated build checks from real playback checks. A green compile does not prove a stream has audible audio or that the GPU decoder is active.

## Automated CI

| Check | Expected result | Current proof |
|---|---|---|
| Qt/MSVC configure and compile | Release executable produced | GitHub Actions workflow |
| Qt runtime deployment | Required Qt DLLs and platform plugins deployed | windeployqt step |
| VLC runtime deployment | libVLC DLLs and VLC plugins copied | Workflow step |
| Portable package | ZIP created | Compress-Archive step |
| Installer package | Inno Setup EXE created | ISCC.exe step |

## Manual Windows 11 playback matrix

Record Windows build, GPU model, driver version, VLC plugin set, file/stream URL (redact tokens), result, audible output, selected audio track, decoder path and logs.

| Test ID | Media | Path to test | Pass condition | State |
|---|---|---|---|---|
| HLS-01 | HLS VOD with AAC audio | HTTP(S) M3U8 | Stable video and audible audio, no repeated buffering | Not run on target PC |
| HLS-02 | HLS live with alternate audio renditions | HTTP(S) M3U8 | Track list refreshes when ES tracks appear; each selectable track produces audio | Not run on target PC |
| IPTV-03 | M3U playlist with EXTINF and relative URLs | Local and hosted M3U | Channel names retained; relative URLs resolve; double-click plays | Not run on target PC |
| IPTV-04 | HLS master playlist | HTTP(S) M3U8 | Master manifest is treated as one stream; playback selects a rendition | Not run on target PC |
| SUB-05 | External SRT/VTT and embedded subtitles | Local file | Subtitle appears and can be turned off | Not run on target PC |
| HEVC-SW-06 | HEVC Main/Main10 sample | Force software decode | Video plays or explicit decoder error recorded; CPU use captured | Not run on target PC |
| HEVC-GPU-07 | Same HEVC sample | Hardware decode any | GPU/video decode engine identified in Windows Task Manager/GPU diagnostics | Not run on target PC |
| AUDIO-08 | MP3/FLAC/WAV local | Local file | Audible output, seek, EQ and spectrum checked | Not run on target PC |
| INSTALL-09 | Clean Windows 11 x64 VM/PC | Installer | Install, launch, play local sample, uninstall cleanly | Not run on target PC |
| PORTABLE-10 | Clean Windows 11 x64 VM/PC | Portable ZIP | Extract to non-admin folder, launch, play local sample | Not run on target PC |

## HLS audio troubleshooting capture

1. Use a non-secret public test stream first. Never commit private IPTV credentials or signed URLs.
2. Confirm the URL opens on the target PC and that the same stream has audio in VLC desktop.
3. Check the stream's audio codec and audio rendition/group in its HLS manifest.
4. Wait for the stream's audio elementary stream (ES) event; the native app refreshes track menus when libVLC reports ES add/delete events.
5. Record the selected track, Windows output device, volume, mute state and libVLC error message.
6. If audio is still absent, capture libVLC verbose logs and compare the same URL with the exact VLC 3.0.24 package. Do not claim fixed based on video-only playback.

## HEVC decoder verification

The app requests --avcodec-hw=any; that is a preference, not proof of GPU decoding. Confirm the active decoder from VLC/libavcodec logs and Windows GPU Video Decode engine. Test a known-good HEVC sample in both software and hardware modes and record the actual result. Hardware capability depends on GPU model, driver, profile, bit depth, chroma format and resolution.

## What CI cannot prove

GitHub-hosted Windows runners do not represent the user's GPU, audio device, IPTV provider or clean machine. Real HLS audio, hardware HEVC, and installation acceptance remain pending until tested on a Windows 11 device.
