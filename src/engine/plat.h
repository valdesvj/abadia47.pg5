/*
 * ABADIA47 - what the engine asks of the calculator (src/main.c on the DM42n, the same file in the PC simulator).
 * (C) 2026 Victor Valdes (valdes.vj@gmail.com) - MIT (LICENSE.MIT)
 */
#ifndef ABADIA_PLAT_H
#define ABADIA_PLAT_H
#include <stdint.h>

/* the player's controls, as VIGASOCO's (Controles) */
enum { IN_UP, IN_DOWN, IN_LEFT, IN_RIGHT, IN_BUTTON1, IN_BUTTON2, IN_SPACE, IN_QUIT, IN_N };

/* waits ms milliseconds, showing the picture and reading the keys; 1 if the player asked to leave (EXIT) */
int  plat_sleep(int ms);
/* the controls as they are now, and whether a control went down since the last plat_input_update */
void plat_input_update(void);
int  plat_held(int in);
int  plat_pressed(int in);
/* sound: the engine's effects and tunes (step 4) */
void plat_sound(int effect);
void plat_music(int tune);           /* -1: silence */

#endif
