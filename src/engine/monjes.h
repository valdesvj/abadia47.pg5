/*
 * ABADIA47 - Adso and the monks. C translation of VIGASOCO's Abadia driver (Adso, Malaquias, Abad, Berengario,
 * Severino, Jorge, Bernardo) by Manuel Abadia - VIGASOCO's licence (LICENSE).
 */
#ifndef ABADIA_MONJES_H
#define ABADIA_MONJES_H
#include "personaje.h"

/* the 8 characters in pj[NUM_PERSONAJES] with the sprites spr[0..7]; fills personajes[] */
void monjes_crea(Personaje *pj, Sprite *spr);
void berengario_capucha(Personaje *p, int puesta);

#endif
