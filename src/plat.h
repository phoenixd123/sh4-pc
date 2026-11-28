// Couche plateforme (PC : src/pc/, Vita : src/vita/).
#pragma once
#include <SDL.h>

void plat_show_window(void);
// Returns the Win32 button ID, or zero if the dialogue could not be shown.
int plat_message_box(const char *title, const char *text, unsigned type);
int plat_pump_events(void);   // 1 if the user asked to quit
int plat_width(void);
int plat_height(void);
/* sh4.ini's look settings, read by the renderer (d3d8/draw.c). */
int plat_filter_mode(void);   /* 0 off, 1 CRT, 2 VHS */
int plat_aniso(void);         /* anisotropic filtering, 1 = off */
int plat_camera_mode(void);   /* 0 normal, 1 over the shoulder, 2 first person */
int plat_grade(void);         /* 0 off, 1 cinematic, 2 vivid */
int plat_fxaa(void);          /* 0 or 1 */
int plat_sharp(void);         /* 0 or 1 */
SDL_Window *plat_sdl_window(void);
