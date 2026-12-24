/* Post-process pass over the presented frame: CRT/VHS filters (sh4.ini filter=) plus enhanced graphics
 * (grade=, fxaa=, sharp=, Options > Enhanced graphics). The pass draws the game's display texture where the plain
 * blit would have put it, so the letterbox stays the blit's. */
#pragma once
#include "gl.h"

int filter_init(void);  /* 1 when the shader is ready; a failure leaves the plain blit in place */
/* mode: 0 off, 1 CRT, 2 VHS. grade: 0 off, 1 cinematic, 2 vivid. fxaa/sharp: 0 or 1. bright: 1.0 = unchanged. */
void filter_draw(GLuint src, int mode, float seconds, int grade, int fxaa, int sharp, float bright);
