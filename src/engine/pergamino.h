/*
 * ABADIA47 - the manuscript (the parchment, its handwriting, the page turns).
 * C translation of VIGASOCO's Abadia driver (Pergamino), by Manuel Abadia - VIGASOCO's licence (LICENSE)
 */
#ifndef ABADIA_PERGAMINO_H
#define ABADIA_PERGAMINO_H
#include <stdint.h>

/* shows a manuscript text from the game (0x0d new line, 0x0a new page, 0x1a end), written stroke by stroke, until
   BUTTON1 or SPACE; returns 1 if the player asked to leave */
int pergamino_muestra(const uint8_t *roms, const uint8_t *texto);

#endif
