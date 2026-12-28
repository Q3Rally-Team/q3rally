# Demo player

For player controls, see [Demos and graphics benchmark](q3rally_manual.html#demos).

The demo browser plays recordings inside its preview panel. Select a demo and
choose Play demo. Pause/Resume (or Space) freezes playback; Restart reloads the
current recording; Stop returns to the empty preview. Back/Escape stops playback
and leaves the browser. The console `demo` command retains full-screen playback.

The preview uses the normal demo parser and cgame to load the recorded map and
render its scene, with game HUD, minimap and rear-view mirror suppressed. It does
not start a new race/server. Map assets still need to load. The engine restores
the browser after UI VM recreation during map loading. The preview viewport uses
the same 640x480 coordinate transform as the menu.

The preview is a view smaller than the screen. The screen space passes of the
OpenGL2 renderer (haze, motion blur, ambient occlusion, wet ground reflections)
read only the view's part of the screen sized depth and colour buffers
(`RB_ViewRect`, `u_ViewRect`) and work out their view rays in the view's own
space, so the preview looks like the game and the exported video.

Engine commands: `demopreview <file>` and `demopreviewstop`. Engine-owned
`cl_demoPlayer` tells cgame and UI when preview playback is active.
Both the engine and updated ui/cgame QVMs must be installed together.

The -10 sec/+10 sec buttons and Left/Right arrow keys seek relative to the
current position. Both directions rebuild from the original gamestate and feed
every snapshot through cgame. Work is split into short batches so the UI stays
responsive. Pause is restored at the destination. A target beyond EOF ends
playback. Long recordings can take time to reconstruct; there is no index cache
or duration timeline yet.

Regression coverage: `python -m pytest tests/test_demo_io.py` exercises actual
production functions with filesystem stubs for malformed lengths, EOF, valid
messages, protocol fallback and write failure cleanup.

The idle preview shows the selected filename, file size and protocol extension.
Preview controls use their full painted rectangles as mouse targets. Recording
status is a compact bottom-left label. Stopping a recording via `stoprecord`
opens a naming menu: Save renames it without overwriting an existing demo;
Keep name or Escape retains the original file. Internal disconnect/shutdown
paths close recordings without opening this menu.

The preview header shows elapsed playback time (MM:SS, or H:MM:SS for long
recordings). The engine publishes cl_demoTime in whole seconds from the current
rendered demo timestamp relative to the first snapshot. Pause freezes the clock;
restart/stop reset it; seeking updates it to the reconstructed position. This is
elapsed time only, not total recording duration.

Missing maps, unsupported protocols, invalid packet lengths, empty recordings
and truncated packets show an error inside the archive preview. Other recoverable
engine errors while previewing also return to the archive after normal VM/memory
cleanup. The next Play attempt clears the previous error. Demo playback never
tries to download map packages from a recorded server. Normal EOF displays a
finished notice; seeking past EOF displays an end-of-recording notice.

## Match replays

Every match is recorded on its own (`client/cl_replays.c`) to
`demos/replay_<date>_<time>_<map>`, without the REC label. The last
`cl_matchReplays` of them stay (default 5, 0 turns it off, at most 50); older
ones are removed when a new one is done. `cl_autoRecordDemo` takes precedence.

- Keeping one: R on the end screen (or the key bound to `savereplay`; the
  footer then reads REPLAY SAVED), or Keep replay in the archive
  (`demokeep <file>`). Either drops the `replay_` prefix, so the file is no
  longer trimmed. `stoprecord` during a match keeps it too and opens the
  naming menu; `record` ends it and starts the player's own recording.
- Labels: beside each match replay a `.txt` (an info string) holds the track,
  mode and place cgame noted from the end screen (`cl_replayInfo`) and the
  date. The archive lists these recordings newest first with that label and
  shows the date in the details; renaming a recording renames its label.
- Engine and cgame: the engine shows cgame every key first (`CG_KEY_EVENT`
  with the peek flag); cgame takes R only on the end screen while a replay
  records and no key is bound to `savereplay`.

Regression coverage: `python -m pytest tests/test_match_replays.py`.

## Lengths, deleting, the selection

- Every recording made from now on gets the `.txt` beside it, the player's
  own too, with its `length` in seconds. The archive shows it in the details
  and after the playback clock (`0:42 / 3:15`). Older recordings show none.
- **Delete** (or the Delete key) removes the selected recording and its label
  after a confirmation (`demodelete <file>`; not the one being recorded or
  played).
- The selection is kept in `ui_demoSelected`, so the archive no longer jumps
  to the first recording when a preview loads its map (the UI restarts then).

## Video export

**Export video** makes an MP4 of the selected recording in `videos/` in the
home folder (`demoexport <file>`). The recording plays full screen at a fixed
frame rate (`cl_exportFps`, 60; it can run slower or faster than real time
while it renders) and every frame goes to ffmpeg (H.264, CRF 20); the sound
(SDL sound backend) is written to a WAV beside it and added at the end (AAC).
A line at the top shows the progress (with a known length) and stays out of
the video: the frame is taken in `SCR_DrawScreenField` before it is drawn.
With framebuffer objects (renderergl2) the frame is read from the render FBO,
resolved first when it is multisampled (MSAA).
Any key cancels, as in every demo; a cancelled export leaves nothing behind.
`cl_exportHud 0` leaves the HUD out. Afterwards the archive comes back with
the result (`cl_exportNotice`).

ffmpeg: `cl_videoEncoder` (a path), else the one in the install's
`tools/ffmpeg/` (beside `baseq3r`; on macOS in the app bundle, `fs_apppath`),
else the system's on the PATH. Every package comes with it (see below). The archive checks
once a session (`videoencodercheck`, result in `cl_videoEncoderFound`) and
offers Export video only with one found. Without libx264 ffmpeg's default MP4
encoder is used. The child process runs without a console window on Windows
(`Sys_ProcessOpenWrite`, `Sys_ProcessRun`).

### The bundled ffmpeg

`tools/ffmpeg/build_ffmpeg.sh TARGET OUTPUT [WORK]` builds it from pinned
FFmpeg and x264 commits (GitHub mirrors): only what the export uses (the
`rawvideo`, `wav` and `mov` demuxers, `libx264`, `mpeg4` and `aac`, the MP4
muxer, the `vflip` and `scale` filters, the `file`, `pipe` and `fd` protocols),
static, with `--enable-gpl` for x264. About 8-9 MB (3.5 MB in the ZIP). OUTPUT
gets `ffmpeg(.exe)`, `README.txt` and the licences; `ffmpeg-source.tar.gz`
(both sources and the script, the GPL's corresponding source) is written next
to it. The **Release packages** workflow builds it per target (cached by the
script's hash), `make_release.py --ffmpeg TARGET=DIR` puts it into
`tools/ffmpeg/` of the package (required unless `--no-ffmpeg`), and
`tools/validate_game_package.py` runs the installed one through the engine's
two commands. Windows builds need MSYS2 (its `nasm` and `pkgconf` packages); `CROSS=x86_64-w64-mingw32`
cross-compiles from Linux.

Regression coverage: `python -m pytest tests/test_video_export.py`.
