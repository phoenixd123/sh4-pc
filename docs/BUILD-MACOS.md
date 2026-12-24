# Building on macOS

The macOS build uses the same C sources as Windows: SDL2, OpenGL (through SDL), and the port's own runtime. It is
built with Homebrew's SDL2 and CMake, and packed into `sh4-pc.app`.

What you need:

| Step | Tools |
| --- | --- |
| Function export (only for the full port) | [Ghidra](https://ghidra-sre.org/) 12 and JDK 21 |
| Recompiler (only for the full port) | Python 3 with [Capstone](https://www.capstone-engine.org/) |
| Compiler | Xcode Command Line Tools (`xcode-select --install`) |
| SDL2 and CMake | Homebrew: `brew install sdl2 cmake` |
| Wine (to play the copy's own `SILENT HILL 4.exe`, launcher-only or the game's executable) | WineHQ or CrossOver; Wine Stable.app in `/Applications` is found automatically |

## Launcher-only build

Without `src/recomp/gen/` the build is the launcher only. **Play** starts the copy's own `SILENT HILL 4.exe` with
Wine (if installed) and waits for it; saves in the copy's `save/` folder are linked to `{data}/save` when `--data`
is used, as on Windows.

```sh
bash tools/build-macos.sh            # build/macos/sh4-pc
bash tools/build-macos.sh --app      # also build/macos-app/sh4-pc.app and dist/sh4-pc-<version>-macOS-<arch>.zip
```

`tools/make-macos-app.sh` copies the SDL2 dylib into `Contents/Frameworks`, fixes the rpath, signs the bundle
ad-hoc and packs the zip. On Apple Silicon, the launcher and SDL2 are arm64; for an Intel build run the same commands
under Rosetta (`arch -x86_64`) with x86_64 Homebrew.

The launcher stores its settings in `~/Library/Application Support/sh4-pc/` (`sh4-pc.ini` for the game folder,
`sh4.ini` for the settings) until a game folder is chosen; with one chosen and no `--data`, `sh4.ini` and the log
stay in the game folder as on Windows.

## The full port

Generate the game code from your own GOG 1.0 gog v5 executable first, exactly as in
[docs/BUILD-WINDOWS.md](BUILD-WINDOWS.md) steps 1 to 3 (`tools/regen.sh` needs Python and Capstone; the paths are
POSIX on macOS). Then run `bash tools/build-macos.sh` (and `--app`). `CMakeLists.txt` sees the generated code in
`src/recomp/gen/` and builds the port, so **Play** runs the recompiled game instead of the copy's executable.

## What is not verified

This was written on a Windows machine without a macOS SDK or a Mac, so **the macOS build has not been compiled or
run**. In particular:

- The game's renderer creates an OpenGL 2.1 compatibility context (`SDL_GL_CONTEXT_PROFILE_COMPATIBILITY`). macOS
  only offers OpenGL up to 4.1 **core** on modern systems, where compatibility-only calls may not work. The
  launcher does not use OpenGL and is the part expected to work; the full port's rendering on macOS is untested
  and may need a compatibility shim or core-profile fixes.
- Wine launching and the `osascript` dialogs have not been run.
- `tools/make-macos-app.sh` follows the same script that works in the sh3-nx repository, adapted to this tree; its
  paths and bundle name are untested here.

See [BUGS.md](../BUGS.md) for the state of the port in general.
