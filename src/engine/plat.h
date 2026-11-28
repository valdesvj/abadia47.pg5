/*
 * ABADIA47 - what the engine asks of the calculator (src/main.c on the DM42n, the same file in the PC simulator).
 * (C) 2026 Victor Valdes (valdes.vj@gmail.com) - MIT (LICENSE.MIT)
 */
#ifndef ABADIA_PLAT_H
#define ABADIA_PLAT_H
#include <stdint.h>

/* the player's controls, as VIGASOCO's (Controles): the game's own keys are the cursors, space (leave an object),
   Q and R together (the mirror), S and N (Adso: do we sleep?), and DEL (pause) */
enum { IN_UP, IN_DOWN, IN_LEFT, IN_RIGHT, IN_BUTTON1, IN_BUTTON2, IN_SPACE, IN_QUIT, IN_ZOOM,
       IN_Q, IN_R, IN_SI, IN_NO, IN_PAUSE, IN_N };

/* shows the picture and waits ms milliseconds; 1 if the calculator is switching off */
int  plat_sleep(int ms);
/* the controls as they are now, and whether a control went down since the last plat_input_update */
void plat_input_update(void);
int  plat_held(int in);
int  plat_pressed(int in);
void plat_zoom(void);
uint32_t plat_ms(void);
/* the pause: a menu over the game; PAUSA_SEGUIR, PAUSA_GUARDAR, PAUSA_CARGAR or PAUSA_SALIR */
enum { PAUSA_SEGUIR, PAUSA_GUARDAR, PAUSA_CARGAR, PAUSA_SALIR };
int  plat_pausa(const char *estado);
/* the saved game (/ABADIA47/ABADIA.SAV): 0 ok; plat_load returns the bytes read, -1 if none */
int  plat_save(const void *buf, int len);
int  plat_load(void *buf, int max);              /* milliseconds, for the random number of the mirror */                /* the next view: room x1.5, whole picture x1.2, 1:1 */
/* sound: the engine's effects (VIGASOCO's SONIDOS) and tunes (step 8) */
enum { SND_ABRIR, SND_APORREAR, SND_CAMPANAS, SND_CERRAR, SND_COGER, SND_DEJAR, SND_ESPEJO, SND_FINAL, SND_FONDO,
       SND_INICIO, SND_PASOS, SND_TINTINEO };
void plat_sound(int effect);
void plat_sound_off(void);
void plat_music(int tune);           /* -1: silence */

#endif
