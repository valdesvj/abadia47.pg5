/*
 * ABADIA47 - the game: its memory, the mirrored graphics, the characters, the main loop, the start and the end.
 * C translation of VIGASOCO's Abadia driver (Juego) by Manuel Abadia - VIGASOCO's licence (LICENSE).
 */
#ifndef ABADIA_JUEGO_H
#define ABADIA_JUEGO_H
#include <stdint.h>

#define JUEGO_FRAME_MS 130          /* a game frame (Abbey's GAME_FRAME_TIME; VIGASOCO waits 0x24 ticks at 300 Hz) */
#define JUEGO_TICKS    0x24         /* the 300 Hz interrupts of a frame: the phrases scroll by them */

extern uint8_t *abadia_roms;

int  juego_init(uint8_t *roms);     /* roms: the game's memory as the Amstrad sees it; 0 ok */
int  juego_run(void);               /* the title, the manuscript, then games until EXIT; returns 1 */
int  juego_paseo(void);
void juego_nueva_partida(int inicia);  /* the screen of a new game (inicia: the logic too) */
int  juego_frame(void);             /* one frame: 0 go on, 1 a new game, 2 leave */             /* Guillermo walks alone (no monks, no time): the WALK test */
void juego_free(void);

#endif
