/*
 * ABADIA47 - the path finder: from room to room on a floor's map, and from position to position in a room, it
 * writes the movement commands that take a character where it wants to go.
 * C translation of VIGASOCO's Abadia driver (BuscadorRutas, FijarOrientacion) by Manuel Abadia - VIGASOCO's licence
 * (LICENSE).
 */
#ifndef ABADIA_BUSCADOR_H
#define ABADIA_BUSCADOR_H
#include "personaje.h"

typedef struct Buscador {
  int generadoCamino;              /* a path was made in this frame (one a frame) */
  int seBuscaRuta;                 /* the character thinking now may look for a path */
  int contadorAnimGuillermo;       /* Guillermo's animation at the start of the frame */
  int numAlternativas, alternativaActual, nivelRecursion;
  int posXIni, posYIni, posXFinal, posYFinal, oriFinal;
  Rejilla *rejilla;                /* its own height grid (heap), or for a moment the shown room's */
} Buscador;

extern Buscador buscador;

int  buscador_init(void);          /* 0 ok, -1 no memory; the search uses the sprite mixer's buffer */
void buscador_free(void);
void buscador_reinicia(void);      /* a new game: the doors' connections as at the start */
void buscador_modifica_puertas(int mascara);
void buscador_genera_acciones(Personaje *p);
int  buscador_busca_camino(Personaje *origen, const Entidad *destino);
int  buscador_busca_en_pantalla(int posXDest, int posYDest);
int  buscador_es_posicion_destino(int posX, int posY, int altura, int alturaBase, int buscandoSolucion);
void buscador_limpia_bits_en_pantalla(void);
const uint8_t *buscador_mapa_vigasoco(int planta);   /* VIGASOCO's map of the floor's rooms (the tests look for it) */

#endif
