/*
 * ABADIA47 - the monks' phrases and the manuscripts, read from the game's own tables. (C) 2026 Victor Valdes - MIT
 */
#ifndef FRASES_H
#define FRASES_H
#include <stdint.h>

#define FRASES_N 0x38                     /* phrases in the game's table */

/* roms: the game's memory as the CPC sees it (the image + 0x4000) */
int frase_decode(const uint8_t *roms, int n, char *buf, int len);
const uint8_t *manuscrito_inicio(const uint8_t *roms);
const uint8_t *manuscrito_final(const uint8_t *roms);

#endif
