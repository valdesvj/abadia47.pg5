/*
 * ABADIA47 - the room builder: a room's blocks of tiles, from the game's data, into the tile buffer and onto the
 * picture. C translation of VIGASOCO's Abadia driver (GeneradorPantallas, Comandos) by Manuel Abadia - VIGASOCO's
 * licence (LICENSE).
 */
#ifndef ABADIA_GENERADOR_H
#define ABADIA_GENERADOR_H
#include <stdint.h>

#define GEN_NIVELES 2            /* depth layers a tile keeps (the Amstrad's 2; VigasocoSDL's VGA remake uses 4) */

typedef struct {
  uint8_t profX[GEN_NIVELES];    /* the tile's depth in x and y (in the grid's coordinates) */
  uint8_t profY[GEN_NIVELES];
  uint8_t tile[GEN_NIVELES];     /* tile number */
} TileInfo;

extern TileInfo (*gen_tiles)[16];    /* the tile buffer: 16x20 tiles of 16x8 pixels, the play area (heap) */

int  gen_init(uint8_t *roms);         /* 0 ok, -1 no memory */
void gen_free(void);
void gen_limpia(int ink);            /* empties the tile buffer and fills the play area */
void gen_genera(const uint8_t *datos);     /* builds a room's blocks into the tile buffer */
void gen_dibuja(int animado);        /* the tile buffer onto the picture (from the centre out, as the game) */
void gen_dibuja_tile(int x, int y, int num);
int  gen_dir_pantalla(int num);      /* where room num's data start in the game's memory */

#endif
