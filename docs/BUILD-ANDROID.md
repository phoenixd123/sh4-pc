# Building for Android

The Android build wraps the same C sources in SDL2's `android-project` template. The port is compiled as
`libmain.so` (the SDLActivity entry point) with the port's Android scaffold in `android/` (activity, manifest,
Gradle build file). It uses OpenGL ES 2.0, so a few desktop-only paths are switched for ES (`gl.h`, `draw.c`,
`filter.c`, `resource.c`).

What you need:

| Step | Tools |
| --- | --- |
| Android SDK and NDK | Android Studio, or the command line tools with `platforms;android-34`, `build-tools;34.0.0`, `cmake;3.22.1` and `ndk;25.2.9519653` (the script pins this NDK version; set `SH4_NDK_VERSION` to build with another installed NDK) |
| JDK | 17 (Android Studio bundles one) |
| SDL2 source | SDL2 **2.30.9** source tree, from <https://github.com/libsdl-org/SDL/releases/tag/release-2.30.9> (set `SH4_SDL_SRC` to it, or put `SDL2-2.30.9` beside the repository or in `/tmp`) |
| Game code (only for the full port) | Python 3 + Capstone and Ghidra, as in [docs/BUILD-WINDOWS.md](BUILD-WINDOWS.md) steps 1 to 3 |

Set `ANDROID_HOME` (or `ANDROID_SDK_ROOT`) to the SDK folder. Then:

```sh
bash tools/build-android.sh              # debug APK (signed with the debug key, installable)
bash tools/build-android.sh --release    # unsigned release APK at app/build/outputs/apk/release/
SH4_ABI="arm64-v8a,armeabi-v7a" bash tools/build-android.sh
```

The script copies SDL2's `android-project` to `build/android-project`, overlays `android/`, copies SDL2's source
into `app/jni/SDL`, writes the `jni/CMakeLists.txt` that adds SDL2 and this repository, and runs Gradle. The APK is
written to `dist/sh4-pc-<version>-Android-<abi>.apk`. A release APK from the script is unsigned; sign it with your
own keystore (`apksigner`) before installing it.

On Windows, run the script from Git Bash or MSYS2. It writes the repository path in the form Windows CMake reads,
and uses the JDK, SDK, CMake, Ninja and NDK that `JAVA_HOME` and `ANDROID_HOME` name. The release APK attached to
the v0.7.0 release, `sh4-pc-0.7.0-Android-arm64-v8a.apk`, is the launcher-only build signed with the Android debug
key (as the debug build is), so it installs directly. That debug key was generated on the build machine and is not
a private release key: a debug build made on another machine has a different key, so it cannot install as an
update over this APK (uninstall it first). The APK is for sideloading, not for a store. It was made from
`bash tools/build-android.sh --release` with `zipalign -p 4` and `apksigner sign --ks ~/.android/debug.keystore
--ks-key-alias androiddebugkey` (the SDK's debug keystore).

## Where the files go on the device

- **The port's own files** (`sh4.ini`, `sh4-pc.ini`, `sh4log.txt`, `mods/`, `screenshots/`, saves) go to the app's
  external storage folder: `Android/data/org.phoenixd123.sh4pc/files/recompdata` (shown as
  `/sdcard/Android/data/org.phoenixd123.sh4pc/files/recompdata` in file managers that can see it, or through USB
  with `adb`). `--data` and `RECOMPLAUNCHER_DATA` still override it.
- **The game folder** is a folder with `SILENT HILL 4.exe` and `data/` inside. Put a copy in the app's files folder
  (`Android/data/org.phoenixd123.sh4pc/files/Silent Hill 4`, readable with `adb` or a file manager) or in shared
  storage (`/sdcard/Silent Hill 4`, or inside `Download`). On Android 11 and newer, shared storage can only be read
  after you allow **All files access** for the app: Settings > Apps > Silent Hill 4 > Permissions > Allow
  management of all files. On Android 10 and older, allow storage access.
- **Options > Game folder** lists the copies the app finds (in the app's files folder, `/sdcard`, `/storage/emulated/0`
  and removable storage; folders whose name contains Silent/Sh4/Hill or that sit in Download/Downloads) and lets you
  **type a path** with the on-screen keyboard. The same screen checks the folder before using it. `SH4_DIR` also sets
  the folder.

## Controls

- **Launcher**: swipes and taps on the touchscreen. Swipe up/down moves the selection; swipe left/right on an
  option row changes its value; a tap picks (**A**). The Android back button goes back (**B**). A gamepad also works.
- **Game folder / Check this copy**: swipe up/down to move, tap to use a listed folder, or tap "Type a path..." to
  type one (Enter uses it, Back cancels; Ctrl+V pastes on a hardware keyboard).
- **Game**: the game's own keyboard and gamepad support is unchanged. **There are no on-screen game controls** —
  the game needs a gamepad (Bluetooth or USB) or a keyboard attached to the device. The launcher-only build starts
  the copy's own `SILENT HILL 4.exe`, which needs Wine, and Wine is not available on Android: **Play only runs
  the recompiled port**, so an APK made without `src/recomp/gen/` cannot start the game and says so in the log.

## What is verified and what is not

The launcher-only Android build compiles on Windows (Git Bash, JDK 17, Android SDK with the tools above, NDK
25.2.9519653, SDL2 2.30.9, Gradle 8.1.1, AGP 8.1.1) and produces an arm64-v8a APK: package
`org.phoenixd123.sh4pc`, version name `0.7.0`, minSdk 19, targetSdk 34, holding `classes.dex`,
`lib/arm64-v8a/libmain.so` and `lib/arm64-v8a/libSDL2.so`. `aapt2 dump badging` shows its package and SDK levels,
`apksigner verify` accepts its v1, v2 and v3 signatures, `zipalign -c -p 4` passes, and its native libraries are
AArch64 ELF files with every symbol resolved.

**It has not been installed or run on a device or emulator.** In particular:

- The GLES 2.0 shader headers and the renderer's ES branches compile, but they have not run on a phone GPU.
- Touch input in the launcher, the Game folder list and typed-path screen, the external storage paths, storage
  permission behaviour and automatic game folder detection have not been tried on a device.
- OpenGL ES 2.0 has no hardware DXT texture compression, so compressed textures are decoded on the CPU on Android;
  the resulting upload path has not been run on a phone GPU. ES 2.0 also rejects partial mip chains and limits
  non-power-of-two textures, which the renderer does not handle yet (see [BUGS.md](../BUGS.md)).
- The full port has not been built for Android (there is no game copy on the build machine). The release APK is
  the launcher-only build, so its Play button cannot start the game on Android.

See [BUGS.md](../BUGS.md) for the state of the port in general.
