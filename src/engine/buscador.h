/*
 * ABADIA47 - the path finder: room to room on a floor, then position to position in a room.
 * C translation of VIGASOCO's Abadia driver (BuscadorRutas, FijarOrientacion) by Manuel Abadia - VIGASOCO's licence
 * (LICENSE).
 */
#ifndef ABADIA_BUSCADOR_H
#define ABADIA_BUSCADOR_H
#include "motor.h"

struct PersonajeIA;

typedef struct Buscador {
  int generadoCamino;              /* a path was made this frame (one a frame) */
  int seBuscaRuta;
  int contadorAnimGuillermo;
  int numAlternativas, alternativaActual, nivelRecursion;
  int posXIni, posYIni, posXFinal, posYFinal, oriFinal;
  Rejilla rejilla;                 /* its own height grid */
  Rejilla *rej;                    /* the grid it searches (Adso borrows the room's) */
} Buscador;

extern Buscador buscador;

int  buscador_init(uint8_t *roms);  /* the search buffer on the heap; 0 ok */
void buscador_free(void);
void buscador_modifica_puertas(int mascara);
void buscador_genera_acciones(struct PersonajeIA *c);
int  buscador_busca_camino(struct PersonajeIA *c, Entidad *destino);
int  buscador_busca_en_pantalla(int xd, int yd);
int  buscador_es_destino(int x, int y, int altura, int base, int buscando);
void buscador_limpia_bits(void);

#endif
