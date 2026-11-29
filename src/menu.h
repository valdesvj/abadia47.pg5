/*
 * ABADIA47 - the game's menu and the settings. (C) 2026 Victor Valdes - MIT (LICENSE.MIT)
 */
#ifndef ABADIA47_MENU_H
#define ABADIA47_MENU_H
enum { VEL_NORMAL, VEL_RAPIDA, VEL_MAX, VEL_N };
enum { MENU_SEGUIR, MENU_CARGADO, MENU_SALIR };
extern int menu_velocidad;
int  menu_juego(void);          /* the menu over the game: MENU_SEGUIR, MENU_CARGADO (a game was loaded), MENU_SALIR */
int  menu_frame_ms(void);       /* a game frame, by the speed chosen */
void menu_lee_config(void);     /* the settings saved, at the start */
#endif
