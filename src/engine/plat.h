/*
 * ABADIA47 - what the engine asks of the calculator (src/main.c on the DM42n, the same file in the PC simulator).
 * (C) 2026 Victor Valdes (valdes.vj@gmail.com) - MIT (LICENSE.MIT)
 */
#ifndef ABADIA_PLAT_H
#define ABADIA_PLAT_H
#include <stdint.h>

/* the player's controls, as VIGASOCO's (Controles) */
enum { IN_UP, IN_DOWN, IN_LEFT, IN_RIGHT, IN_BUTTON1, IN_BUTTON2, IN_SPACE, IN_QUIT, IN_ZOOM, IN_YES, IN_NO, IN_QR, IN_MENU, IN_N };   /* IN_QR: the original Q+R (the mirror) */

/* shows the picture and waits ms milliseconds; 1 if the calculator is switching off */
int  plat_sleep(int ms);
/* the controls as they are now, and whether a control went down since the last plat_input_update */
void plat_input_update(void);
int  plat_held(int in);
int  plat_pressed(int in);
void plat_zoom(void);
uint32_t plat_ms(void);              /* a millisecond clock */                /* the next view: room x1.5, whole picture x1.2, 1:1 */
/* sound: the game's effects and tunes (engine/musica.h: SFX_*, TUNE_*) */
void plat_sound(int effect);
void plat_music(int tune);           /* -1: silence */

int  plat_menu(void);               /* the menu over the game: PLAT_SEGUIR, PLAT_CARGADO (a game was loaded), PLAT_SALIR */
enum { PLAT_SEGUIR, PLAT_CARGADO, PLAT_SALIR };
int  plat_frame_ms(void);           /* a game frame, by the speed chosen (120: the CPC's) */
#endif
