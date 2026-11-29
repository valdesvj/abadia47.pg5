/*
 * ABADIA47 - the monks: Malaquias, the Abbot, Berengario, Severino, Jorge, Bernardo.
 * C translation of VIGASOCO's Abadia driver (Malaquias, Abad, Berengario, Severino, Jorge, Bernardo) by Manuel Abadia,
 * (c) 2003-2005 the VIGASOCO Project Team - VIGASOCO's licence (LICENSE), credits in NOTICE.
 *
 * Their faces are the Amstrad's graphics; their places are read where the game keeps them (3 bytes each: x, y,
 * orientation << 6 | height): Malaquias 0x3cab (9), the Abbot 0x3cc9 (10), Berengario 0x3cea (6), Bernardo 0x3cea
 * (5), Severino 0x3d02 (4), Jorge 0x3cf3 and 0x3d0e. The game changes some of them while it plays (as here).
 */
#include <stdlib.h>
#include "motor.h"
#include "personajes.h"
#include "logica.h"

static Entidad *lugares;              /* the monks' places, 36 (heap) */
#define lMalaquias  (lugares + 0)
#define lAbad       (lugares + 9)
#define lBerengario (lugares + 19)
#define lSeverino   (lugares + 25)
#define lJorge      (lugares + 29)
#define lBernardo   (lugares + 31)

/* the monks' thinking (monjes_ia.c); until a monk's is ported, it keeps to its place */
void malaquias_piensa(PersonajeIA *c) __attribute__((weak));
void abad_piensa(PersonajeIA *c) __attribute__((weak));
void berengario_piensa(PersonajeIA *c) __attribute__((weak));
void severino_piensa(PersonajeIA *c) __attribute__((weak));
void jorge_piensa(PersonajeIA *c) __attribute__((weak));
void bernardo_piensa(PersonajeIA *c) __attribute__((weak));

static void quieto(PersonajeIA *c) { (void)c; }

void monjes_free(void) { free(lugares); lugares = NULL; }
Entidad *monjes_lugares(int *n) { *n = 36; return lugares; }

int monjes_init(Malaquias *m, Abad *a, Berengario *b, Severino *s, Jorge *j, Bernardo *n, Sprite *spr, uint8_t *roms) {
  if (!lugares) lugares = calloc(36, sizeof *lugares);
  if (!lugares) return -1;
  monje_init(&m->ia, &spr[0], 0xb1cb);
  monje_init(&a->ia, &spr[1], 0xb167);
  monje_init(&b->ia, &spr[2], 0xb22f);
  monje_init(&s->ia, &spr[3], 0xb103);
  monje_init(&j->ia, &spr[4], 0xb2f7);
  monje_init(&n->ia, &spr[5], 0xb293);
  lugares_lee(roms, 0x3cab, lMalaquias, 9);
  lugares_lee(roms, 0x3cc9, lAbad, 10);
  lugares_lee(roms, 0x3cea, lBerengario, 6);
  lugares_lee(roms, 0x3cea, lBernardo, 5);
  lugares_lee(roms, 0x3d02, lSeverino, 4);
  lugares_lee(roms, 0x3cf3, &lJorge[0], 1);
  lugares_lee(roms, 0x3d0e, &lJorge[1], 1);
  m->ia.posiciones = lMalaquias; m->ia.mascarasPuertasBusqueda = 0x3f;
  a->ia.posiciones = lAbad;      a->ia.mascarasPuertasBusqueda = 0x3f;
  b->ia.posiciones = lBerengario; b->ia.mascarasPuertasBusqueda = 0x3f;
  s->ia.posiciones = lSeverino;  s->ia.mascarasPuertasBusqueda = 0x2f;
  j->ia.posiciones = lJorge;     j->ia.mascarasPuertasBusqueda = 0x3f;
  n->ia.posiciones = lBernardo;  n->ia.mascarasPuertasBusqueda = 0x3f;
  m->ia.piensa = malaquias_piensa ? malaquias_piensa : quieto;
  a->ia.piensa = abad_piensa ? abad_piensa : quieto;
  b->ia.piensa = berengario_piensa ? berengario_piensa : quieto;
  s->ia.piensa = severino_piensa ? severino_piensa : quieto;
  j->ia.piensa = jorge_piensa ? jorge_piensa : quieto;
  n->ia.piensa = bernardo_piensa ? bernardo_piensa : quieto;
  b->estaVivo = s->estaVivo = j->estaVivo = 1;
  return 0;
}
