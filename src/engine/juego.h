/*
 * ABADIA47 - the game: its memory, the mirrored graphics, the main loop.
 * C translation of VIGASOCO's Abadia driver (Juego) by Manuel Abadia - VIGASOCO's licence (LICENSE).
 */
#ifndef ABADIA_JUEGO_H
#define ABADIA_JUEGO_H
#include <stdint.h>

#define JUEGO_FRAME_MS 120          /* a game frame: 0x24 Amstrad interrupts */

extern uint8_t *abadia_roms;

int  juego_init(uint8_t *roms);     /* roms: the game's memory as the Amstrad sees it; 0 ok */
enum { JUEGO_SALIR = 1, JUEGO_OTRA, JUEGO_FINAL };
int  juego_partida(void);           /* the game: JUEGO_SALIR (EXIT), JUEGO_OTRA (failed, play again), JUEGO_FINAL (solved) */
int  juego_paseo(void);             /* the same (the disk check's WALK) */
void juego_free(void);

#endif
