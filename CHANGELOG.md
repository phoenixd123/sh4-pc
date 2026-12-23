# Changelog

## 0.7.0 — more settings, macOS and Android builds

### Added

- **Settings people asked for**, in the launcher's Options screen (which now scrolls), in `sh4.ini` and in
  `recomplauncher.json`:
  - **Master volume** (`volume=`, 0-100, default 100), applied to the final audio mix, movie audio included.
  - **Brightness** (`brightness=`, percent, default 100, range 50-150; Options offers 80/90/100/110/120),
    applied in the gamma blit or the filter pass.
  - **Stick deadzone** (`deadzone=`, percent, default 15, Options offers 5/10/15/20/25).
  - **Language** (`language=`, default English; French, German, Italian, Spanish), passed to the runtime as
    `SH4_LANG` for a new game profile.
  - **Resolution** choices for 2560x1440 (1440p) and 3840x2160 (4K).
  - **Colour grade** (off/cinematic/vivid), **edge smoothing** and **sharpening** are now separate rows instead of
    one "Enhanced graphics" switch.
  - **Open saves folder** and **Reset settings** (keeps the game folder and Nexus key) rows.
  - `recomplauncher.json` lists the new settings, defaults and the Screenshots and Logs folder buttons.
- **macOS build**: `tools/build-macos.sh` and `tools/make-macos-app.sh` build `sh4-pc.app` with Homebrew's SDL2
  (SDL2 and sdl2-compat's SDL3 dylibs bundled, ad-hoc signed, zipped as `dist/sh4-pc-<version>-macOS-<arch>.zip`).
  The launcher uses `osascript` dialogs, `open` for folders, and Wine for the copy's own executable (with a POSIX
  symlink for `save/` to `{data}/save`). The port's settings live in `~/Library/Application Support/sh4-pc/` until
  a game folder is chosen. See [docs/BUILD-MACOS.md](docs/BUILD-MACOS.md).
- **Android build**: `tools/build-android.sh` plus the `android/` scaffold (activity, manifest, Gradle, package
  `org.phoenixd123.sh4pc`) built on SDL2 2.30.9's `android-project`; the port is `libmain.so`. OpenGL ES 2.0
  shader headers and renderer branches, software DXT textures on Android, launcher drawn with `SDL_Renderer` and
  controlled by touch swipes/taps, the Android back button, fullscreen window, port files in the app's external
  storage folder (`recompdata`) and automatic detection of a game folder (app folder, shared storage). The
  Game folder row lists the copies found on the device and lets the player type a path, since Android has no
  desktop folder dialog; Reset settings asks inside the launcher. See [docs/BUILD-ANDROID.md](docs/BUILD-ANDROID.md).
  The launcher-only build now compiles: `sh4-pc-0.7.0-Android-arm64-v8a.apk` in the 0.7.0 release is that build,
  signed with the Android debug key. On Android it is the launcher only: Play cannot start the game (no Wine on
  Android), so playing needs a build from your own copy.

### Fixed

- **The Android build compiles.** `PORT_NAME` is now defined on every platform, not only on Windows. The
  launcher-only build gives the game's `F_*` and `x86_*` symbols empty definitions in `src/recomp/launcher_stubs.c`,
  because Android's linker refuses a library with unresolved symbols. `tools/build-android.sh` writes the
  repository path in the form Windows CMake reads when run from Git Bash or MSYS2, and pins the NDK version to
  25.2.9519653 (`SH4_NDK_VERSION` changes it).

### Changed

- `<SDL2/SDL_*.h>` includes changed to `<SDL_*.h>` so building against any SDL2 package works.
- `CMakeLists.txt` uses the current source directory for assets, so the repository can be added as a
  subdirectory of SDL2's Android CMake project.
- `say()` shows a native message box on macOS too (log only on Android or with `SH4_HEADLESS`).

### Tested

- The Windows launcher-only build compiles and links, and `tools/package-windows.sh` writes
  `dist/sh4-pc-0.7.0-Windows-x64.zip`.
- `recomplauncher.json` parses as JSON.
- Headless launcher check: opening Options and leaving writes the new keys and defaults (`volume=100`, `brightness=100`, `deadzone=15`, `language=English`) to `sh4.ini`.
- The Android launcher-only build compiles and links on Windows with Git Bash (`bash tools/build-android.sh`, and
  `--release`) using JDK 17, Android SDK platform 34, build-tools 34.0.0, CMake 3.22.1, NDK 25.2.9519653 and SDL2
  2.30.9. The arm64-v8a APK was checked: `aapt2 dump badging` (package `org.phoenixd123.sh4pc`, version name
  `0.7.0`, minSdk 19, targetSdk 34), `apksigner verify` (v1, v2 and v3, Android debug key), `zipalign -c 4`, and the
  archive holds `classes.dex`, `lib/arm64-v8a/libmain.so` and `lib/arm64-v8a/libSDL2.so` with no unresolved `F_*`
  symbols.

### Not tested

- **The macOS build has not been compiled or run** (no macOS SDK or Mac here). The launcher is the part expected
  to work; the full port's OpenGL 2.1 compatibility context is likely not usable on macOS's core-profile OpenGL.
- **The Android APK has not been installed or run on a device or emulator** (it was compiled and inspected only).
  The ES 2.0 renderer branches (including mipmap levels and NPOT textures, which ES 2.0 rejects where desktop GL
  accepts them) compile but have not run on a phone GPU; touch input, the typed-path folder screen, external
  storage paths and automatic game folder detection are unverified. The APK is the launcher-only build, so it
  cannot start the game on Android; the full port has not been built for Android.
- Still no copy of Silent Hill 4 on this machine: the new settings' in-game effect (volume, brightness, deadzone,
  language, 1440p/4K) has not been seen against the running game.

## 0.6.0 — saves backed up under RecompLauncher

### Added

- **Launcher-only saves go to `{data}/save`.** The release starts the copy's own `SILENT HILL 4.exe`, which writes
  its saves into `save/` beside its executable. When RecompLauncher starts it (`--data` / `RECOMPLAUNCHER_DATA`),
  that `save/` folder is now made a directory link to `{data}/save`, the folder `recomplauncher.json` lists. Saves
  already in the copy are copied into `{data}/save` first. RecompLauncher now backs up and restores them, and the
  Saves button opens the folder that receives them. If the copy folder is not writable the link is skipped and
  the game saves into its own folder as before.

### Tested

- The Windows launcher-only build compiles and links, and the packaged zip contains the updated manifest and
  README.
- Headless check with a dummy `SILENT HILL 4.exe`: a `save/` folder with an old save is copied into `{data}/save`
  and replaced by a link; a save the started executable writes into `save/` lands in `{data}/save`.

### Not tested

- Still no copy of Silent Hill 4 on this machine: the original game's real save writes and RecompLauncher itself
  were not run here.

## 0.5.0 — RecompLauncher fixes, camera presets removed

Fixes for starting the game from RecompLauncher, and the untested camera presets are gone.

### Fixed

- **Easy Setup arguments:** `recomplauncher.json` now passes `--game={input:game}` and `--data={data}`, each flag
  and its value in one argument as the RecompLauncher guide asks. A separate `--game` could be left without its
  value when the copy was not chosen. The argument parser also no longer takes a following `--flag` as a value.
- **The RecompLauncher listing title:** the README's first markdown heading was inside a shell code block
  (`# 1. Ghidra exports...`), so recomplauncher.com titled the game with it. The README now starts with
  `# Silent Hill 4: The Room — PC`.
- **The launcher-only release accepts any PC copy** with `SILENT HILL 4.exe` beside `data/`. It has no
  recompiled code and only starts that copy's own executable, so the GOG 1.0 gog v5 SHA-256 check is now kept
  for the port build made from a copy; it was refusing working copies in the launcher-only release with exit
  code 2.
- **Starting the copy's executable** now uses the wide-character `CreateProcessW` with a quoted command line, so
  a game folder with spaces or non-ASCII characters in its path works. Exit code 2 now only means the folder is
  not a Silent Hill 4 copy; a failure to start the executable returns 1.
- **Play in the launcher-only build waits for the copy's executable**, like `--game` does, so RecompLauncher sees
  the whole session and the game's exit code.

### Removed

- **Camera presets** (`camera=`, Options > Camera): First person only zoomed the picture and still drew the
  player, and the lens could move 3D passes that are not the world. The `uLens` shader change, the Options row and
  the `camera=` key are removed; old `camera=` lines in `sh4.ini` are left alone and ignored. They return when
  they can be tested with the game.

### Tested

- The Windows launcher-only build compiles and links, and `tools/package-windows.sh` writes
  `dist/sh4-pc-0.5.0-Windows-x64.zip` with `sh4-pc.exe`, `SDL2.dll`, `README.txt` and `recomplauncher.json` at the
  top. `recomplauncher.json` passes the RecompLauncher schema and all eight settings keys exist in code.
- Headless launcher checks: plain start opens the launcher, `--game=<missing>` exits 2 with its message, and the
  `RECOMPLAUNCHER=1` Options run writes `sh4.ini` without a camera key.

### Not tested

- Still no copy of Silent Hill 4 on this machine: starting a real copy's `SILENT HILL 4.exe`, game behaviour and
  RecompLauncher itself were not run here.

## 0.4.0 — RecompLauncher support

Easy Setup, settings and updates through [RecompLauncher](https://recomplauncher.com/game/sh4-pc). Nothing
changes for players who start the port without its new arguments.

### Added

- **`recomplauncher.json`** at the repo root and at the top of every release zip: Easy Setup asks for the GOG
  folder (checked for `SILENT HILL 4.exe`), `start` runs `sh4-pc.exe --game <folder> --data <data>`, and the
  game's page shows the `sh4.ini` settings (resolution, fullscreen, V-Sync, picture filter, anisotropic
  filtering, colour grade, edge smoothing, sharpening). It lists the saves (`{data}/save`), logs, screenshots and
  mods folders, Open Saves Folder and Open Mods Folder buttons, exit code 2 for a refused copy, and turns
  ReShade looks off because the port has its own filters.
- **`--game <folder>`**: starts straight away and skips the launcher window. The folder (or its exe) still goes
  through the same SHA-256 check; exit code 2 means the copy was refused. In the launcher-only build it starts the
  copy's own `SILENT HILL 4.exe` and waits for it to close, so the launcher that started it sees the whole
  session.
- **`--data <folder>` / `RECOMPLAUNCHER_DATA`**: one data path for everything the port writes. `sh4.ini`,
  `sh4-pc.ini`, `sh4log.txt`, `mods/`, `screenshots/`, the shader cache (`cache/`) and, in a build from your own
  copy, `save/` and `camera.cfg` go there instead of the game folder. RecompLauncher passes `{data}`.
- **`tools/package-windows.sh`**: packs `sh4-pc.exe`, `SDL2.dll`, `README.txt` and `recomplauncher.json` at the
  top of `dist/sh4-pc-<version>-Windows-x64.zip`. The self-updater accepts the new `Windows-x64` asset name.
- A **Get it on RecompLauncher** badge at the top of the README.

### Changed

- **The self-update is off under RecompLauncher**: with `RECOMPLAUNCHER=1`, Options shows "RecompLauncher keeps
  this up to date" instead of Check for updates, and no GitHub request is made.
- The release zip is named `sh4-pc-0.4.0-Windows-x64.zip` (system and processor in the name).

### Tested

- The Windows launcher-only build compiles and links, and `tools/package-windows.sh` writes the zip with all four
  files at the top.
- The launcher starts with no new arguments and with `--game` pointing at a non-copy (exit code 2), and the
  `RECOMPLAUNCHER=1` and `--data` paths are exercised headless.

### Not tested

- There is still no copy of Silent Hill 4 on this machine, so `--game` with a real copy, the original executable
  and the game's own save writes through `--data` were not run end to end. RecompLauncher itself was not run
  against the file: it was checked against its schema and guide only.

## 0.3.0 — camera presets and enhanced graphics

Quality-of-life options that ship on by default where that is safe, and can be switched off in **Options**.

### Added

- **Camera presets** (`camera=0/1/2`, **Options > Camera**): Normal, Over the shoulder and First person. SH4
  uploads one pre-combined world-view-projection matrix per draw, so the presets are applied after the clip
  position is formed (`uLens` in every translated vertex shader): a pan and field-of-view change on depth-tested
  3D targets only. Menus, movies, the HUD and square shadow targets are untouched.
- **Enhanced graphics** (`grade=`, `fxaa=`, `sharp=`, **Options > Enhanced graphics**, on by default): edge-aware
  five-tap smoothing, an unsharp mask, and a cinematic (or vivid) colour grade, added to `src/d3d8/filter.c`'s
  present pass. The pass now also runs when `filter=0`, as a pass-through carrying only these stages.
- `sh4.ini` gained `camera=`, `grade=`, `fxaa=` and `sharp=`; Options writes them together with the older keys,
  preserving unrelated lines.

### Tested

- The Windows launcher-only build compiles and links (62 translation units).
- The vertex-shader translator's output contains the `uLens` uniform and the clip-space lens line (host test on
  `vs_translate`, then removed).
- The launcher's scripted Options run: five Downs reach **Camera**, Right sets **Over the shoulder**, Down and
  Right switch **Enhanced graphics** off, and `sh4.ini` gets `camera=1 grade=0 fxaa=0 sharp=0`; a second run with
  no changes writes the defaults `camera=0 grade=1 fxaa=1 sharp=1`.

### Not tested

- The camera presets and the graphics stages have not been seen in the game: there is no copy of SH4 here, and
  the headless launcher has no GL context. The GLSL is compiled only at runtime, so the framing and the final
  image are unverified.

## 0.2.0 — the launcher services from the Silent Hill 3 port

The find/launch/mod half of this fork's Silent Hill 3 launcher, brought over to SH4 where the renderer allows it.

### Added

- **CRT and VHS filters** (`filter=0/1/2` in `sh4.ini`, **Options > Filter**), drawn by a GLSL 1.20 pass in
  `src/d3d8/filter.c` over the same letterboxed viewport the plain blit used. A shader that fails to build leaves
  the plain blit in place.
- **Anisotropic filtering** (`aniso=`, default 8, **Options > Anisotropic filtering**), applied in the sampler with
  the extension checked once; a driver without it keeps the game's own filtering.
- **The Mods screen** (**Mods** in the menu, **M** anywhere): installed mods from `mods/` and the Nexus Mods list
  for Silent Hill 4 from `api.nexusmods.com`, using the player's own `nexus_key=` in `sh4.ini`. A downloads and
  installs, N opens the page, R refreshes, B goes back. Automatic downloads are a Nexus Premium API feature; a
  free key is told that and pointed at the page, which is not worked around.
- **Options > Import a .zip download**: a pre-installed copy (a Full-Rip zip with `SILENT HILL 4.exe` and `data/`)
  is unpacked beside itself by a new streaming ZIP reader (`zip_extract_file`, so a multi-gigabyte archive is never
  held in memory) and the folder inside it becomes the game. No `tar.exe`, which also makes it work under Proton.
- **PlayStation 2 discs now offer PCSX2** when it is installed (`%LOCALAPPDATA%\Programs\PCSX2`,
  `%ProgramFiles%\PCSX2`, then PATH). Without it, the message is unchanged and still says the port cannot run MIPS
  code. This is where the console release is actually playable, not here.
- **Options > Check for updates** and `src/pc/updater.c`: the newest GitHub release of `phoenixd123/sh4-pc`, its
  win64 launcher zip, and a one-shot script that puts the launcher, `SDL2.dll` and `README.txt` in place after the
  launcher exits and starts it again. `SH4_UPDATE_API` and `SH4_UPDATE_DRYRUN` exist for local testing.
- `sh4.ini` gained `filter=`, `aniso=` and `nexus_key=`; saving from Options preserves every other line.
- **Tests**: the ZIP reader's new file-list sniff and streaming extraction are covered by `tools/test-mods.sh`
  (17 assertions).

### Tested

- The Windows build (zig cc, launcher-only) compiles and links 62 translation units.
- `tools/test-mods.sh`: all assertions pass, including a fixture game download recognised by its file list and
  streamed out of the archive.
- The launcher runs headless with scripted keys, enters Options, changes **Filter** to CRT, saves, and writes
  `filter=1` (plus `aniso=8`) to `sh4.ini`; it exits cleanly.

### Not tested

- The filters, anisotropic filtering, the Nexus screen and the updater have not been run against a game or the
  live services here: there is no copy of SH4 on this machine and no Nexus account. The Nexus API path and the
  update download are exercised only by their code paths, not by a live request.
- **Freecam, the camera modes and HD texture packs are not in this release.** SH4's renderer passes combined
  matrices inside its vertex-shader constants (there is no view matrix to shift) and uploads textures by offset
  with no keyed path; both need the game to develop against. See README, "Not ported".

## 0.1.0 — the first PC build

sh4vita is a PlayStation Vita port. This release is the same recompiled game with the Vita layer replaced by a
desktop one, and a launcher in front of it.

### Added

- **Windows (x86-64).** `src/pc/` replaces `src/vita/`: an SDL2 window at the chosen resolution, a desktop OpenGL
  context created lazily by the renderer, keyboard input translated to the DirectInput key numbers the game asks
  for, and a gamepad through SDL's controller API. The game's own D3D8 → OpenGL layer, DirectSound, DirectInput and
  Win32 bridges are sh4vita's, unchanged.
- **A launcher**: a warning screen every launch starts with, then **Play**, **Options** and **Credits**. It is drawn
  on the CPU into a 1280x720 canvas and scaled to the window, so it needs no shaders and hands the game a clean GL
  state. The images are built into the binary (`assets/*.bmp`, drawn by `tools/launcher_assets.py`).
- **Options**, written to `sh4.ini` in the game folder: resolution (720p, 1080p, 1366x768, 1024x768, 640x480),
  borderless fullscreen, and vsync. The window is created from them at Play, and the game is told the same size
  through `SH4_RES`, which is what its field of view and its menu layout read.
- **The game folder is asked for once.** Options holds **Game folder**, **Game file or disc** and **Check this
  copy**, using the shell's own dialogs, and drops on the window are recognised too. The folder is saved in
  `sh4-pc.ini` beside the port.
- **A copy check that names what it found**: a folder is playable only when `SILENT HILL 4.exe` hashes to the GOG
  "1.0 gog v5" executable (`cf7081a6…21dd0`); another build's hash is printed instead of a guess, a PlayStation 2
  disc is named (with its boot program when the image can be read), and a `.zip` is offered as a mod.
- **Mods**: `mods/<name>/files/...` overrides any file the game opens for reading, through the same host-path
  function the Win32 file calls use; `mods/load_order.txt` and `mod.ini` set the order. **Options > Install a mod**
  takes a `.zip`, unpacks it through a staging folder, works its shape out (`files/` or `mod.ini` as it stands, one
  wrapper folder, or loose `data/...`) and loads it without a restart. [MODDING.md](MODDING.md).
- **F12 screenshots** (`screenshots/sh4-<date>-<time>.png`, at the game's resolution) and **F11** fullscreen.
- **A launcher-only build**, used for the release zip: with no generated code the same tree links a binary whose
  Play starts the copy's own `SILENT HILL 4.exe`. A build from your own copy runs the port.
- **Build scripts**: `tools/regen.sh` (executable → `src/recomp/gen`) and `tools/build-windows.sh` (zig cc, no
  MSYS2). `CMakeLists.txt` builds both shapes and defines `PORT_LAUNCHER_ONLY` itself when `gen/` is empty.
- **Documentation**: [README.md](README.md), [docs/BUILD-WINDOWS.md](docs/BUILD-WINDOWS.md),
  [MODDING.md](MODDING.md), [CREDITS.md](CREDITS.md), [BUGS.md](BUGS.md).

### Fixed

- The launcher's warning screen used to drop a press made while "Press A" was still fading in, and then wait for a
  second one. It remembers the press.
- The window used to be created at the port's 640x480 default. It now follows `sh4.ini`.

### Changed

- The recompiler writes `src/recomp/gen/` instead of `port/gen/`, so one tree holds the port and its generated code
  (which is never versioned).
- The log rotates in the game folder (`sh4log.txt`, with the previous launches kept as `sh4log.txt.01`…), as on the
  Vita.

### Not in this release

- **No game code.** The release zip is the launcher only; the executable is built from your own copy, because it is
  that copy's code.
- **Nothing has been played through here.** This tree was written on a machine without the game: the launcher was
  built and driven, the runtime compiles, and that is the extent of what was checked. [BUGS.md](BUGS.md) says what
  each remaining item needs.
- No shader cache bundle, no texture packs and no button remapping: the Vita port's shader cache is built by its own
  tooling, and SH4 has no hash-keyed texture path here.
