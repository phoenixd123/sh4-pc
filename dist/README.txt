SH4-PC launcher
===============

This is the launcher built from the sh4-pc source in this repository, with
the recompiled game code left out. That code is generated from *your* copy of
Silent Hill 4: The Room (GOG, "1.0 gog v5"), so no ready-made binary can
contain it.

What works in this build
- the warning screen, the menu, Options (resolution, fullscreen, vsync, CRT or
  VHS filter, anisotropic filtering, camera preset, enhanced graphics, game
  folder, a game file or disc, check this copy, import a .zip download, install
  a mod, check for updates - or "RecompLauncher keeps this up to date" when
  RecompLauncher starts it) and the credits roll
- what you hand it: a game folder, the game's own SILENT HILL 4.exe, a
  PlayStation 2 disc image (.iso, .bin, .cue), or a pre-installed game
  download (.zip with SILENT HILL 4.exe and data/ inside). Each one is
  identified from its contents: the executable by its SHA-256, so another
  release is named instead of started; a PS2 disc is named with the program it
  boots and offered to PCSX2 when that is installed; the zip is unpacked
  beside itself without needing tar.exe.
- the folder you point it at is remembered in sh4-pc.ini beside the
  executable, and the launcher's settings are written to sh4.ini in the game
  folder.
- mods: Options > Install a mod takes a .zip and puts it in mods/ beside the
  game. Mods (or M) opens the Mods screen: what is installed, and the Nexus
  Mods list for Silent Hill 4 with your own nexus_key= in sh4.ini.
- Check for updates asks GitHub for the newest release and installs it after
  the launcher closes.

Filters, anisotropic filtering, the camera presets, the enhanced-graphics
stages and the Nexus screen have not been run against the game here (there is
no copy of it on the machine that built this). They are not claimed to work
beyond what compiling proves. The camera presets are lens changes: First
person is a tight lens and still draws the player, and the HUD does not move.

What does not work in this build
- Play as the port. The game's own code is the recompiled part, which is
  missing here, so Play offers to start the copy's own SILENT HILL 4.exe
  (the GOG executable). Build from your copy for the port itself:
  docs/BUILD-WINDOWS.md.

RecompLauncher
  The zip carries recomplauncher.json. Easy Setup asks for your GOG folder
  (SILENT HILL 4.exe beside data/) and starts the game with
  sh4-pc.exe --game <folder> --data <data>. Under RecompLauncher the port's
  files (sh4.ini, sh4-pc.ini, sh4log.txt, mods/, screenshots/, cache/) go to
  the data folder recompdata instead of the GOG folder. This launcher-only
  build starts the copy's own SILENT HILL 4.exe; that executable still writes
  its saves into the GOG folder. The self-update row is off under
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
