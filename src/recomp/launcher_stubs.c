/* Empty stand-ins for the recompiled game code, compiled only when src/recomp/gen is empty: the launcher-only
 * build (the release APK, and CMake builds without the generated folder). The runtime in src/rt and src/d3d8
 * names game functions (F_*) and the game's function and import tables (x86_*); without the generated code
 * those names are undefined. Android loads the port as a shared library and the linker wants every symbol
 * defined, so they get these empty definitions here. tools/build-windows.sh makes the same stand-ins at link
 * time. A launcher-only build does not run the recompiled game, so nothing calls them. The list holds the symbols
 * the linker reported undefined when libmain.so was built without it: add a line here for each new F_* or x86_*
 * symbol that a launcher-only link reports undefined. */
#include <stdint.h>

void F_00401570(void) {}
void F_00401ec0(void) {}
void F_00406f50_orig(void) {}
void F_00408030_orig(void) {}
void F_00408960_orig(void) {}
void F_00409530_orig(void) {}
void F_00409a30_orig(void) {}
void F_0040a880_orig(void) {}
void F_00415ee0_orig(void) {}
void F_00415ef0_orig(void) {}
void F_0041abc0(void) {}
void F_0041ac30(void) {}
void F_0041d670_orig(void) {}
void F_0041eac0(void) {}
void F_0041f360(void) {}
void F_0041f570_orig(void) {}
void F_004203a0_orig(void) {}
void F_00420a70(void) {}
void F_00420a90(void) {}
void F_00420b50(void) {}
void F_00433f00_orig(void) {}
void F_0050c2a0_orig(void) {}
void F_0050c440_orig(void) {}
void F_005176a0_orig(void) {}
void F_00517c30_orig(void) {}
void F_00517e60_orig(void) {}
void F_00518830_orig(void) {}
void F_00523aa0_orig(void) {}
void F_00523e40_orig(void) {}
void F_005254f0_orig(void) {}
void F_00526490_orig(void) {}
void F_00526810_orig(void) {}
void F_00526be0_orig(void) {}
void F_00528a50_orig(void) {}
void F_0052d710_orig(void) {}
void F_0052e0b0_orig(void) {}
void F_0054bae0_orig(void) {}
void F_0054cc10_orig(void) {}
void F_00551f80_orig(void) {}
void F_00552000_orig(void) {}
void F_00553c70_orig(void) {}
void F_00554350_orig(void) {}
void F_00559a10_orig(void) {}
void F_00561a20_orig(void) {}
void F_00563d20_orig(void) {}
void F_00573a20_orig(void) {}

/* The tables the runtime walks at start-up: empty, so nothing is read from them. */
const uint32_t x86_entry = 0;
const unsigned x86_functab_n = 0;
const unsigned x86_iat_n = 0;
const struct { uint32_t a; void (*f)(void); } x86_functab[] = {{0, 0}};
const struct { unsigned slot; void (*f)(void); const char *name; } x86_iat[] = {{0, 0, 0}};
