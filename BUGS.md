# Bugs

What is known against this port, and what a fix needs. "Fixed here" means the defect was found in this tree and
corrected; "open" means it needs the game running to diagnose, and the next step is written down.

## Fixed in this fork

| Was | What was wrong | Fix |
| --- | --- | --- |
| The warning screen ignored the first press | The "Press A" loop required a key *and* the end of its fade, so a press made during the fade was consumed and thrown away; the screen then waited for a second one. | The press is remembered (`pressed`), and the loop leaves as soon as the fade is done. |
| The window was always 640x480 | The desktop layer was sh4vita's test harness: one fixed size, and the game told about it through the environment only. | The window is created from `sh4.ini`, and `SH4_RES` is set from the same value so the game's field of view and menus match. |
| Play in a build without game code fell into stub functions | `gen/` generates the game's functions; without it the link was satisfied by empty stubs. | `CMakeLists.txt` and `tools/build-windows.sh` build the launcher-only variant (Play starts the copy's own executable) instead of a port that cannot run. |

## Open

### 1. The port has not been played

This tree was written without a copy of the game on the machine. What is verified: the runtime and launcher compile
(x86-64, zig cc and mingw-w64), the launcher-only binary runs, its menus write `sh4.ini`, and the copy check
identifies an executable by hash. What is **not** verified: the recompiled game running, the D3D8 → GL path on a
desktop driver, audio, movies, mods being picked up by the game, and the F12 screenshot path.

**What a fix needs:** build from your own copy and play it. A failure writes `sh4log.txt` in the game folder (the
previous 19 launches are kept beside it), which names the last Windows calls and any fatal; that is what makes the
next step decidable.

### 2. Mods are not exercised in game

`mods/<name>/files/...` is consulted by `w32_host_path`, the function every emulated file open and attribute query
goes through, so a mod file stands in for the game's own at the same relative path. That mapping is all that could
be tested here; a mod that the game reads through a path the bridge never sees (an archive read by offset, for
instance) would be missed.

**What a fix needs:** a mod replacing one file the game loads early (a room or a model archive), `mods/` enabled,
and a log line per override. `rt_log` already names the resolution; what is missing is the proof that the game
opens the overridden path.

### 3. Continue on the title screen stays greyed out

Inherited from sh4vita: the title's **Continue** is inert; **Load** resumes a save. Not a regression here.

### 4. Heavy scenes can drop below 30 fps

The game logic runs at 30 Hz; rendering is interpolated toward 60 where the machine can afford it. Sh4vita measured
this on a Vita; a desktop GPU has far more headroom, but no frame timings have been taken here, so no claim is made.

### 5. No widescreen switch

SH4 sizes its field of view and its 2D from the back buffer, so a 16:9 `resolution=` is the widescreen presentation
and a 4:3 size is the original one. There is no separate toggle to restore 4:3 camera framing at a 16:9 resolution,
because the game has no such switch to drive.

### 6. Photosensitivity warning and Konami logos

They are the game's own screens, drawn by the recompiled code; nothing in this fork changes them.

### 7. Saves

Saves are the game's own files in its folder (`save/`), written through the Win32 bridges. Under RecompLauncher,
or with `--data <folder>` / `RECOMPLAUNCHER_DATA`, they are written to `save/` in that data folder instead
(`recompdata/save`). Nothing migrates them between versions, because the format is the game's; keep a copy before
switching builds. The launcher-only build runs the copy's own `SILENT HILL 4.exe`; when `--data` (or
`RECOMPLAUNCHER_DATA`) is set, the copy's `save/` is made a directory link to `{data}/save` before it starts
(existing saves are copied there first), so RecompLauncher backs them up. If the copy folder is not writable, the
link is skipped and the game saves into its own folder as before.

### 8. Camera presets were removed until they can be tested

The 0.3.0 camera presets were clip-space lenses in the vertex shader: they panned and zoomed projected 3D
targets, but **First person** only tightened the lens and still drew the player, and the lens could also move 3D
passes that are not the world. They are removed in 0.5.0: there is no `camera=` setting, no Options row, and no
`uLens` transform in the translated shaders. **Freecam also remains absent.**

**What a fix needs:** a trace of the constant registers each vertex shader reads for a frame (the port already
logs shader source and constants), then the matrix registers found by comparing two frames with a known camera
move; with those, the view can be moved before projection, only on world draws, and the player draw hidden.

### 9. The 0.7.0 settings are not seen against the running game

`volume=`, `brightness=`, `deadzone=` and `language=` are read and written by the launcher, the platform getters
supply them, `dsound.c` applies the volume to the final mix, `dinput.c` applies the deadzone, `draw.c`/`filter.c`
apply the brightness, and `SH4_LANG` is set before the game starts. Without the game on the build machine none of
those effects has been observed in play; the 1440p/4K resolutions are in the window table, but the game's own
layout at those sizes is untested.

**What a fix needs:** build from a copy, change each value, and check the log and the picture/sound.

### 10. macOS build is untested; the Android build is not run on a device

The macOS build (`tools/build-macos.sh`, `tools/make-macos-app.sh`) was written without a Mac and has not been
compiled or run. The Android build (`tools/build-android.sh`, `android/`) compiles on Windows (Git Bash, JDK 17,
NDK 25.2.9519653, SDL2 2.30.9) and its launcher-only APK `sh4-pc-0.7.0-Android-arm64-v8a.apk` is attached to the
0.7.0 release, but it has not been installed or run on a device or emulator, and the full port has not been built
for Android. Known risks:
- macOS offers only OpenGL 4.1 **core** on modern systems, while the game's renderer asks for a 2.1 compatibility
  context; the launcher (no OpenGL) is expected to work, the full port's rendering may not.
- Android runs OpenGL ES 2.0; the shader header and ES branches compile, but the CPU DXT decode path, the
  `SDL_Renderer` launcher, touch swipes/taps, the Game folder list and typed-path screen, the external-storage
  folder and the automatic game folder lookup have not been exercised on a GPU or phone.
- OpenGL ES 2.0 limitations in the full port: textures with a partial mip chain have no `GL_TEXTURE_MAX_LEVEL`
  (they may be incomplete and draw black), non-power-of-two textures need clamp wrapping and a non-mipmap filter,
  and translated shaders that address constant arrays with a computed index may not compile on strict ES 2.0
  drivers. These need the game on a device to see and fix.
- On Android 11+ the shared storage can only be read after the player allows "All files access" for the app
  (Settings > Apps > Silent Hill 4 > Permissions); before that only the app's own files folder is readable.
- Android has no in-game touch controls: the game needs a gamepad or keyboard. Wine is not available on Android,
  so a launcher-only APK cannot start the copy's executable.
- On macOS/Linux the `copy_check.c` desktop code outside macOS (no system dialog; Wine and `xdg-open` only) is
  unbuilt here.

**What a fix needs:** build on a Mac (Xcode + Homebrew SDL2), and install the APK on an Android device (and build
the full port there), then fix what the compiler and device report.

### 11. HD texture packs are not supported

Mods replace game files by path (`mods/<name>/files/...`), which is enough for archives, models and scripts. The
Silent Hill 3 port also replaced individual textures by a key over the pixels uploaded; SH4's texture path is
paletted/DXT and keyed by archive offset, and this tree never computes such a key. **What a fix needs:** a dump
hook in `tex_upload` that expands the formats the game uses, a stable key (level 0 bytes, format, size and
palette) and a lookup before upload. It needs the game to produce a corpus to test against.

### 12. The Nexus screen and the updater are not verified against the live services

Both were built and compiled, and their failure paths are written, but this machine has no Nexus account and no
published release to update from. **What a fix needs:** a personal `nexus_key=` for the list, a Premium account
for the download path, and a tagged release whose asset is named `...-Windows-x64.zip` or `...win64.zip` for the updater. The Nexus game
domain used is `silenthill4`; if the site's domain differs the list answers 404 and the code says so.

### 13. The filters and anisotropic filtering are not seen running

They compile into the Windows build and their settings round-trip, but no frame has been drawn through them here
(no game). **What a fix needs:** any scene with `filter=1` or `filter=2` in `sh4.ini`, and a driver without
`GL_EXT_texture_filter_anisotropic` to confirm `aniso=` leaves rendering unchanged.
