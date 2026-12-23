SH4-PC launcher
===============

This is the launcher built from the sh4-pc source in this repository, with
the recompiled game code left out. That code is generated from *your* copy of
Silent Hill 4: The Room (GOG, "1.0 gog v5"), so no ready-made binary can
contain it.

What works in this build
- the warning screen, the menu, Options (a scrolling list: resolution up to
  4K, fullscreen, V-Sync, CRT or VHS filter, anisotropic filtering, colour
  grade, edge smoothing, sharpening, master volume, brightness, stick deadzone,
  language, game folder, a game file or disc, check this copy, import a .zip
  download, install a mod, check for updates - or "RecompLauncher keeps this
  up to date" when RecompLauncher starts it - open saves folder, reset
  settings) and the credits roll
- what you hand it: a game folder with SILENT HILL 4.exe beside data/ (any PC
  copy; a port build made from your own copy additionally checks the
  executable's SHA-256 and needs GOG 1.0 gog v5), a PlayStation 2 disc image
  (.iso, .bin, .cue), or a pre-installed game download (.zip with
  SILENT HILL 4.exe and data/ inside). A PS2 disc is named with the program
  it boots and offered to PCSX2 when that is installed; the zip is unpacked
  beside itself without needing tar.exe.
- the folder you point it at is remembered in sh4-pc.ini beside the
  executable, and the launcher's settings are written to sh4.ini in the data
  folder (recompdata under RecompLauncher or --data) or in the game folder.
- mods: Options > Install a mod takes a .zip and puts it in mods/ beside the
  game. Mods (or M) opens the Mods screen: what is installed, and the Nexus
  Mods list for Silent Hill 4 with your own nexus_key= in sh4.ini.
- Check for updates asks GitHub for the newest release and installs it after
  the launcher closes.

Filters, anisotropic filtering and the enhanced-graphics stages have not been
run against the game here (there is no copy of it on the machine that built
this). They are not claimed to work beyond what compiling proves. The camera
presets from 0.3.0 were removed: First person only zoomed the picture.

Platforms
- Windows is the tested build. macOS and Android builds are made from the
  same source (docs/BUILD-MACOS.md, docs/BUILD-ANDROID.md). The macOS build
  has not been compiled or run. The Android launcher-only build compiles and
  its APK is on the 0.7.0 release, but it has not been installed or run on a
  device. On Android the port uses OpenGL ES 2.0; the launcher works by
  touch, the game needs a gamepad and a port build (not the launcher-only
  APK).

What does not work in this build
- Play as the port. The game's own code is the recompiled part, which is
  missing here, so Play starts the copy's own SILENT HILL 4.exe (the PC
  executable in the game folder) and waits for it. Build from your copy for
  the port itself: docs/BUILD-WINDOWS.md.

RecompLauncher
  The zip carries recomplauncher.json. Easy Setup asks for your game folder
  (SILENT HILL 4.exe beside data/) and starts the game with
  sh4-pc.exe --game=<folder> --data=<data>. Under RecompLauncher the port's
  files (sh4.ini, sh4-pc.ini, sh4log.txt, mods/, screenshots/, cache/) go to
  the data folder recompdata instead of the game folder. This launcher-only
  build starts the copy's own SILENT HILL 4.exe; before it starts, the copy's
  save folder is linked to recompdata/save (existing saves are copied there
  first), so RecompLauncher backs up and restores the game's saves.
  The settings on the game's page are written to recompdata/sh4.ini; the
  copy's own executable does not read them. The self-update row is off under
  RecompLauncher.

Usage
  sh4-pc.exe "D:\Games\Silent Hill 4"
  sh4-pc.exe "D:\Games\Silent Hill 4\SILENT HILL 4.exe"
  sh4-pc.exe "D:\Silent Hill 4.iso"
  sh4-pc.exe --game "D:\Games\Silent Hill 4" [--data "D:\SH4 Data"]
or drop any of those onto the executable or the launcher window. With nothing
given the launcher opens with no game: Play says what is missing, and Options
holds the rows that fix it. --game starts straight away and skips the launcher
window; --data (or RECOMPLAUNCHER_DATA) moves the files the port writes there.

F11 is fullscreen and F12 takes a screenshot in game, in a build made from
your own copy.

Silent Hill 4: The Room is Konami's. No game files are included.
