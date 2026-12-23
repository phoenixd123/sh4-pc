# Silent Hill 4: The Room — PC

<p align=center><b>0.7.0</b> — ported to PC by <b>phoenixd123</b></p>

<a href="https://recomplauncher.com/game/sh4-pc"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

A native, statically recompiled port of the PC version of **Silent Hill 4: The Room** for **Windows**, with
**macOS** and **Android** builds from the same tree (see [docs/BUILD-MACOS.md](docs/BUILD-MACOS.md) and
[docs/BUILD-ANDROID.md](docs/BUILD-ANDROID.md); the macOS build is untested, and the Android APK in the release is
the launcher only, see below). It is not an emulator: the game's x86 executable is translated to C ahead of time, and that C is compiled for the machine you
build it on. The Windows API the game expects (Direct3D 8, DirectSound, DirectInput, kernel32, user32) is
reimplemented on top of SDL2 and OpenGL.

<p align=center><b><a href="https://github.com/phoenixd123/sh4-pc/releases/latest">Download the Windows or Android launcher</a></b>
(no build needed). Both are the launcher only: the game's code is recompiled from your own
<code>SILENT HILL 4.exe</code>, so the full game is built from your copy, not downloaded — see
<a href="docs/BUILD-WINDOWS.md">docs/BUILD-WINDOWS.md</a>.</p>

This is a separate project that started from **[sh4vita](https://github.com/vallfrr/sh4vita)** by vallfrr, the
PlayStation Vita port whose recompiler and runtime are almost everything that makes the game run at all. **Who did
what is in [CREDITS.md](CREDITS.md)**, and the state of every known problem is in **[BUGS.md](BUGS.md)**.

> [!NOTE]
> No game files are included. You need your own copy of the GOG release, and you build the executable yourself from
> it; the recompiler reads your `SILENT HILL 4.exe`.

## What this fork adds to sh4vita

- **A Windows build.** SDL2 window and desktop OpenGL instead of the Vita layer, with a real launcher in front of
  the game: a warning screen, Play, Options, and a credit roll.
- **Options that stick.** `sh4.ini` holds the settings; the launcher edits them with a scrolling Options screen
  and the game window is created to match. Resolution goes up to `2560x1440` (1440p) and `3840x2160` (4K),
  alongside 720p, 1080p, 1366x768 and the 4:3 sizes 1024x768 and 640x480. There are separate rows for colour grade
  (off, cinematic, vivid), edge smoothing, sharpening, **master volume** (0-100%), **brightness** (80-120%),
  **stick deadzone** (5-25%) and the default **language** (English, French, German, Italian, Spanish), plus
  **Open saves folder** and **Reset settings**.
- **It remembers your game.** The folder is checked and saved in `sh4-pc.ini` beside the port, so later
  launches go straight to the launcher. A port built from your own copy checks the executable's SHA-256, not its
  name; the launcher-only release accepts any PC copy with `SILENT HILL 4.exe` beside `data/`, because it starts
  that copy's own executable. A path argument, `SH4_DIR` and a folder dropped on the window all work, and a
  PlayStation 2 disc is named as one instead of failing silently.
- **Mods**, installed from the launcher: `mods/<name>/files/…` replaces any file the game opens for reading, with
  `mods/load_order.txt` and `mod.ini` (`name=`, `enabled=`, `priority=`) setting the order. See [MODDING.md](MODDING.md).
- **Screenshots**: **F12** writes the presented frame to `screenshots/sh4-<date>-<time>.png` at the game's own
  resolution. **F11** toggles borderless fullscreen.
- **A Mods screen** (**Mods** in the menu, or **M** anywhere in the launcher): the mods installed from `mods/` on
  the left, and the Nexus Mods list for Silent Hill 4 on the right, straight from the official API with the
  player's own key (`nexus_key=` in `sh4.ini`). **A** downloads and installs a mod, **N** opens its page (the way
  to install without Nexus Premium), **R** refreshes, **B** goes back.
- **Two looks over the whole frame** (`filter=` in `sh4.ini`, or Options > Filter): CRT scanlines with a warm tube
  and darker corners, or a VHS pass with colour bleed, grain and a slow roll. Off by default; a shader that fails
  to build leaves the plain blit alone.
- **Anisotropic filtering** (`aniso=`, default 8, 1 = off), which is what keeps a texture sharp at grazing angles.
- **Enhanced graphics** (`grade=`, `fxaa=`, `sharp=`, or Options > Enhanced graphics, on by default): a five-tap
  edge-aware smoothing pass, an unsharp mask, and a cinematic colour grade, all in the same GLSL 1.20 pass as the
  CRT/VHS filters. The Options row switches the pack together; the three `sh4.ini` keys switch each stage on its
  own (`grade=2` is the vivid grade).
- **The game download, imported**: **Options > Import a .zip download** takes a pre-installed copy (a Full-Rip zip
  with `SILENT HILL 4.exe` and `data/` inside), unpacks it beside itself with the launcher's own streaming ZIP
  reader, and makes the folder inside the game. No `tar.exe`, so it works under Proton too. A PlayStation 2 disc
  is still refused, but now offers to open it in PCSX2 when the emulator is installed.
- **Updates from the launcher**: **Options > Check for updates** asks GitHub for the newest release of this
  repository and, with a yes, downloads it and replaces the launcher, `SDL2.dll`, `README.txt` and
  `recomplauncher.json` once the launcher exits (a one-shot script starts it again). When RecompLauncher starts
  the game (`RECOMPLAUNCHER=1`), that row reads "RecompLauncher keeps this up to date" and no update is checked or
  installed, because RecompLauncher installs releases itself.
- **A build that works without the game.** With no generated code, the same tree builds a launcher-only binary —
  the release download — where Play offers to start the copy's own `SILENT HILL 4.exe`.

The recompiled game itself is untouched: it is the same code sh4vita produces, from the same executable. Nothing
has been played through in this fork; see [BUGS.md](BUGS.md).

## Getting it running

1. **Your own game.** Silent Hill 4: The Room from **GOG**, version **"1.0 gog v5"**: the folder holding
   `SILENT HILL 4.exe` beside `data/`, `demo/`, `movie/` and `sound/`. The executable's SHA-256 must be
   `cf7081a6c78dbe51f6dc2e1c9bd978d8486f1d7b59d7a3b88e027c9b39f21dd0`; the launcher checks it and says what it
   found when it is another version.
2. **Build once, from your copy.** There is no binary download of the game: the recompiler turns *your* executable
   into C, so a build belongs to the copy it was made from. Python 3 with Capstone, Ghidra 12 (for the function
   export), and MSYS2's mingw-w64 + SDL2 + CMake (or the bundled zig script, which needs no MSYS2):
   [docs/BUILD-WINDOWS.md](docs/BUILD-WINDOWS.md).
3. **Start it.** `build/windows/sh4-pc.exe`, with `SDL2.dll` beside it. The launcher remembers the folder you pick
   in **Options > Game folder**, and Play starts the port.
4. **Mods are optional**: a `mods/` folder in the game folder, or **Options > Install a mod** with a `.zip`.

### The launcher-only download

The release download, `sh4-pc-0.7.0-Windows-x64.zip`, is the launcher built from this tree with the generated
game code left out; `tools/package-windows.sh` packs it into `dist/` after `tools/build-windows.sh`.
It accepts any PC copy with `SILENT HILL 4.exe` beside `data/`, remembers it, edits `sh4.ini` and installs mods;
**Play starts that copy's own `SILENT HILL 4.exe`** and waits for it, because there is no recompiled code in it.
A build made from your own copy runs the port instead, and needs the GOG 1.0 gog v5 executable. The zip also has
`recomplauncher.json` at the top for RecompLauncher.

The release also holds `sh4-pc-0.7.0-Android-arm64-v8a.apk` for arm64-v8a Android devices, built from the same
tree with `tools/build-android.sh`. It is the launcher-only build too, signed with the Android debug key: **on
Android, Play cannot start the game**, because the copy's own `SILENT HILL 4.exe` needs Wine and Android has no
Wine. Playing on Android needs the recompiled port built from your own copy. The launcher uses touch (swipes and
taps) and a gamepad also works; the game itself has no on-screen controls, so it needs a gamepad or a keyboard.
The APK was compiled and its contents checked, but **it has not been installed or run on a device**.

### RecompLauncher

`recomplauncher.json` in the repo root and at the top of every release zip gives RecompLauncher the whole setup
(the file follows the [RecompLauncher guide](https://github.com/elripalda/RecompLauncher)). Easy Setup asks for
your game folder (`SILENT HILL 4.exe` beside `data/`), starts `sh4-pc.exe --game=<folder> --data=<data>`, and
shows the settings from `sh4.ini` on the game's page: resolution (up to 4K), fullscreen, V-Sync, picture filter,
anisotropic filtering, colour grade, edge smoothing, sharpening, master volume, brightness, stick deadzone and
language. In the launcher-only release those settings are written to
`{data}/sh4.ini` for a port build; the copy's own `SILENT HILL 4.exe` does not read them. Exit code `2` means the
folder is not a Silent Hill 4 copy (no `SILENT HILL 4.exe` beside `data/`); the launcher shows what to do.

Under RecompLauncher, `--data` (or `RECOMPLAUNCHER_DATA`) moves the files the port writes to `{data}`
(`recompdata`): `sh4.ini`, `sh4-pc.ini`, `sh4log.txt`, `mods/`, `screenshots/`, the shader cache in `cache/`, and
in a build from your own copy the game's `save/` folder and `camera.cfg`. A build from your own copy saves there,
so RecompLauncher backs them up and keeps them through updates. The launcher-only build starts the copy's own
`SILENT HILL 4.exe` and waits for it to close; before it starts, `<game folder>/save` is made a directory link to
`{data}/save` (saves already in the copy are copied there first), so the original executable's saves are backed up
and restored too. The Mods and Saves buttons on the game's page open `{data}/mods` and `{data}/save`. Without `--data` and `RECOMPLAUNCHER_DATA`, everything stays in the game folder as before.

`--game <folder>` starts straight away and skips the launcher window; without it the launcher opens as before.
By hand: `sh4-pc.exe --game "D:\Games\Silent Hill 4" --data "D:\Games\Silent Hill 4\recompdata"`.

## Where the game files come from

Silent Hill 4: The Room was sold on four CDs in 2004 and re-released digitally by GOG. A port built from your
copy recompiles the **GOG 1.0 gog v5** executable, and only that one: the shapes of its functions are what the
recompiler was written against, and another build's code would translate into something that crashes rather than
runs. That build pins the SHA-256 rather than the file name, and names the hash it found when the copy is another
release. The launcher-only release has no recompiled code, so it accepts any PC copy with `SILENT HILL 4.exe`
beside `data/` and starts that copy's own executable.

**The PlayStation 2 release cannot be used.** It is a MIPS binary with the console's own data formats and hardware;
this port is a recompilation of the PC build. Point the launcher at a PS2 image and it says exactly that, naming
the program the disc boots when it can read one, instead of failing silently.

No disc check, no installer and no optical drive is involved at run time: the port reads the executable as a file
and supplies its own Windows layer.

## Settings

`sh4.ini`, in the game folder (every line optional); under RecompLauncher or `--data` it is `{data}/sh4.ini`.
The launcher's Options screen writes all of these except `nexus_key=`, which is the player's own secret:

| Setting | Effect |
| --- | --- |
| `resolution=1280x720` | the default; `1920x1080`, `1366x768`, `2560x1440`, `3840x2160`, `1024x768`, `640x480` are offered. The game sets its field of view from the back buffer, so a 16:9 size is the widescreen presentation |
| `fullscreen=0` | `1` starts borderless on the desktop; **F11** toggles it in game |
| `vsync=1` | `0` lets the game present as fast as it can |
| `filter=0` | a look over the whole frame: `0` off, `1` CRT (scanlines, warm tube, darker corners), `2` VHS (colour bleed, grain, slow roll) |
| `aniso=8` | anisotropic filtering, 1-16 (default 8, `1` = off) |
| `grade=1` | colour grade: `0` off, `1` cinematic (default), `2` vivid |
| `fxaa=1` | edge smoothing, `0` or `1` (default 1) |
| `sharp=1` | sharpening, `0` or `1` (default 1) |
| `volume=100` | master volume 0-100 (default 100), applied to the final mix (sound effects, music and movie audio) |
| `brightness=100` | brightness percent 50-150 (default 100, the Options screen offers 80, 90, 100, 110, 120); scales the finished picture |
| `deadzone=15` | gamepad stick deadzone percent 0-40 (default 15) |
| `language=English` | default language for a new game profile: `English`, `French`, `German`, `Italian` or `Spanish`; an existing profile keeps its saved language |
| `nexus_key=` | the player's own Nexus Mods API key, read by the Mods screen. `SH4_NEXUS_KEY` in the environment does the same for a test run |

The port keeps one file of its own beside the executable (or in `{data}` under RecompLauncher / `--data`):
`sh4-pc.ini`, holding `game=`, the folder the launcher was pointed at. Environment variables for debugging: `SH4_DIR` (the game folder, as an argument), `SH4_GUEST_MB` (guest
memory, default 512), `SH4_RES` (what the game is told about the window; the launcher sets it), `SH4_HEADLESS` (no
dialog boxes), `SH4_KEYS` (a scripted key list, for the launcher's own tests).

## Controls

The game's own PC bindings are what the keyboard uses: the port translates SDL scancodes to the DirectInput key
numbers `SILENT HILL 4.exe` asks for, so W A S D, the arrow keys, Return and Escape mean what they do in the 2004
release. A gamepad uses sh4vita's fixed layout (no remapping): left stick moves, right stick turns, ✕ acts,
○ runs/cancels, △ opens items, □ the map, Start pauses, and **L + □** / **R + ○** are the item-info and dodge
combos.

**F11** fullscreen and **F12** screenshots are the port's own. In the launcher, **M** opens the Mods screen from
anywhere, **A** picks and **B** goes back; the D-pad and left stick move, and Start also picks.

## Building

You need the game (step 1 above): the code generator reads `SILENT HILL 4.exe`. The full page is
[docs/BUILD-WINDOWS.md](docs/BUILD-WINDOWS.md).

- **macOS**: [docs/BUILD-MACOS.md](docs/BUILD-MACOS.md) — `tools/build-macos.sh` and `tools/make-macos-app.sh`
  build `sh4-pc.app` with Homebrew's SDL2. **Not compiled or run on a Mac**; the launcher is the part expected to
  work, and the full port's OpenGL 2.1 compatibility context is unlikely to work on macOS's core-profile OpenGL.
- **Android**: [docs/BUILD-ANDROID.md](docs/BUILD-ANDROID.md) — `tools/build-android.sh` builds an APK from SDL2's
  `android-project` with the scaffold in `android/` (OpenGL ES 2.0, touch in the launcher, no in-game touch
  controls: a gamepad is needed). Options > Game folder lists the copies found on the device and takes a typed
  path. The launcher-only build compiles and its APK is in the v0.7.0 release, **but it has not been installed or
  run on a device**; the full port has not been built for Android.

```sh
python -m venv .venv && .venv/bin/pip install capstone      # the recompiler's disassembler
mkdir -p game && cp "/path/to/SILENT HILL 4.exe" game/sh4.exe

# 1. Ghidra exports the function list (once per copy of the game)
analyzeHeadless <project-dir> sh4 -import game/sh4.exe \
  -scriptPath re/ghidra -postScript ExportFunctions.java re/out/functions.json -deleteProject

# 2. The recompiler writes src/recomp/gen (about 68 MB of C)
tools/regen.sh

# 3a. CMake + mingw-w64 + SDL2
cmake -S . -B build/windows -G Ninja && cmake --build build/windows

# 3b. or zig, with no MSYS2 install
SH4_SDL=/path/to/SDL2-2.30.9/x86_64-w64-mingw32 tools/build-windows.sh
```

Without `src/recomp/gen`, the same commands produce the launcher-only binary.

## Licence

The original code in this repository — the launcher, the mod system, the Windows entry point and the build scripts —
is under the **GNU General Public License v3.0**, because it is built on sh4vita's GPL-3 runtime and recompiler.
Third-party components keep their own licences: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) and
[LICENSES/](LICENSES). Neither licence covers Silent Hill 4.

**Silent Hill 4: The Room** is © Konami. Created by **Team Silent**. This project is not affiliated with, endorsed
by or sponsored by Konami or GOG. Use your own copy; do not ask for game files.

## Not ported from the Silent Hill 3 launcher

**Freecam (F1)** has no equivalent here, and is not pretended to: the Silent Hill 3 port shifts the view matrix,
while SH4's renderer hands pre-combined world-view-projection matrices to its own vertex shaders, so there is no
single view matrix to move without reverse-engineering each shader. **HD texture packs** are missing for the same
kind of reason: SH4 uploads paletted and DXT textures by offset, and this tree has no keyed texture path to replace
them through. Both need the game running to develop against; [BUGS.md](BUGS.md) says so.

The **camera presets** from 0.3.0 were removed in 0.5.0: First person only zoomed the picture and still drew the
player, and the lens could move 3D passes that are not the world. They come back when they can be tested against
the running game; §8 of [BUGS.md](BUGS.md) has the next step.
