cmake_minimum_required(VERSION 3.20)
project(sh4pc C)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

# Who the port is by: the launcher's credit roll and its title.
set(PORT_AUTHOR "phoenixd123" CACHE STRING "Name shown in the launcher's credits")
set(PORT_NAME "SH4-PC" CACHE STRING "Title shown under the menu")

# The game's C code is generated from the player's own SILENT HILL 4.exe (tools/regen.sh); it is never versioned.
file(GLOB GEN CONFIGURE_DEPENDS src/recomp/gen/*.c)
file(GLOB RT CONFIGURE_DEPENDS
     src/rt/*.c src/win32/*.c src/d3d8/*.c src/dx/*.c src/pc/*.c src/mods/*.c src/third_party/tlsf/*.c src/third_party/miniz/*.c)

# Android builds the SDL entry point as libmain.so (SDLActivity loads it). Every other system builds a program.
if(ANDROID)
  add_library(main SHARED ${GEN} ${RT})
  set(SH4_TARGET main)
else()
  add_executable(sh4-pc ${GEN} ${RT})
  set(SH4_TARGET sh4-pc)
endif()
target_include_directories(${SH4_TARGET} PRIVATE src src/rt src/win32 src/d3d8 src/dx src/mods src/third_party src/recomp/gen)
# The lifted code wraps on purpose and reads guest memory through casts.
target_compile_options(${SH4_TARGET} PRIVATE -fwrapv -fno-strict-aliasing)
set_source_files_properties(${GEN} PROPERTIES COMPILE_OPTIONS "-w")

file(SHA1 ${CMAKE_CURRENT_SOURCE_DIR}/assets/splash.bmp SPLASH_SHA1)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
  ${CMAKE_CURRENT_SOURCE_DIR}/assets/splash.bmp ${CMAKE_CURRENT_SOURCE_DIR}/assets/logo.bmp ${CMAKE_CURRENT_SOURCE_DIR}/assets/font.bmp)
set_source_files_properties(src/pc/launcher.c PROPERTIES COMPILE_DEFINITIONS
  "SRC_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}\";PORT_AUTHOR=\"${PORT_AUTHOR}\";PORT_NAME=\"${PORT_NAME}\""
  OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/splash.bmp;${CMAKE_CURRENT_SOURCE_DIR}/assets/logo.bmp;${CMAKE_CURRENT_SOURCE_DIR}/assets/font.bmp")

if(NOT GEN)
  # No game code: this is the launcher-only build, which is what the release zip is. Play then offers to start the
  # copy's own SILENT HILL 4.exe. The runtime still names the game's functions and tables (F_* and x86_*), so empty
  # stand-ins give those names a definition: Android's linker refuses a library with undefined symbols.
  message(STATUS "src/recomp/gen is empty: building the launcher only (run tools/regen.sh for the port itself)")
  target_compile_definitions(${SH4_TARGET} PRIVATE PORT_LAUNCHER_ONLY)
  target_sources(${SH4_TARGET} PRIVATE src/recomp/launcher_stubs.c)
endif()

if(ANDROID)
  # Built from android-project (tools/build-android.sh): SDL2 is a target in the same CMake build, and SDLActivity
  # calls the SDL_main entry point this shared library exports.
  target_compile_definitions(${SH4_TARGET} PRIVATE _CRT_SECURE_NO_WARNINGS)
  target_link_libraries(${SH4_TARGET} PRIVATE SDL2 GLESv2 m)
elseif(WIN32)
  # mingw-w64 (MSYS2) or clang, with SDL2's mingw development package.
  find_package(SDL2 REQUIRED)
  target_compile_definitions(${SH4_TARGET} PRIVATE SDL_MAIN_HANDLED _CRT_SECURE_NO_WARNINGS)
  target_compile_options(${SH4_TARGET} PRIVATE -Wno-macro-redefined)  # rt.h's WINAPI bridge vs the SDK's
  # A Windows program, not a console: the launcher has no terminal behind it, and the log is a file.
  target_link_options(${SH4_TARGET} PRIVATE -Wl,--subsystem,windows)
  target_link_libraries(${SH4_TARGET} PRIVATE SDL2::SDL2 opengl32 m user32 gdi32 winmm imm32 ole32 oleaut32 version uuid winhttp
                        advapi32 setupapi shell32 comdlg32 dinput8)
elseif(APPLE)
  # macOS: Homebrew's SDL2 (brew install sdl2), with the system's OpenGL 2.1 compatibility context loaded through
  # SDL. tools/make-macos-app.sh puts the SDL2 dylib in sh4-pc.app/Contents/Frameworks, so the rpath looks there.
  list(APPEND CMAKE_PREFIX_PATH /opt/homebrew /opt/homebrew/opt/sdl2 /usr/local /usr/local/opt/sdl2)
  find_package(SDL2 CONFIG REQUIRED)
  target_compile_definitions(${SH4_TARGET} PRIVATE SDL_MAIN_HANDLED _CRT_SECURE_NO_WARNINGS)
  target_link_libraries(${SH4_TARGET} PRIVATE SDL2::SDL2 m pthread)
  target_link_options(${SH4_TARGET} PRIVATE "-Wl,-rpath,@executable_path/../Frameworks")
else()
  # Other desktop systems (untested): GL is reached through SDL at run time.
  find_package(SDL2 REQUIRED)
  target_compile_definitions(${SH4_TARGET} PRIVATE SDL_MAIN_HANDLED)
  target_link_libraries(${SH4_TARGET} PRIVATE SDL2::SDL2 m pthread)
endif()
