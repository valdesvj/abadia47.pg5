/*
 * ABADIA47 - the characters that think: their command buffer, turning and stepping, the monks' sprites.
 * C translation of VIGASOCO's Abadia driver (PersonajeConIA, Monje, SpriteMonje) by Manuel Abadia - VIGASOCO's
 * licence (LICENSE).
 */
#ifndef ABADIA_IA_H
#define ABADIA_IA_H
#include "personaje.h"

enum { POS_GUILLERMO = -1, POS_ABAD = -2, POS_LIBRO = -3, POS_PERGAMINO = -4 };

typedef struct PersonajeIA {
  Personaje p;                     /* first: a PersonajeIA is a Personaje */
  int numBitAcciones, pensarNuevoMovimiento, accionActual, posAcciones;
  uint8_t bufAcciones[0x30];       /* the commands to follow, a bit string */
  int mascarasPuertasBusqueda;     /* the doors the path finder may go through for it */
  int aDondeVa, aDondeHaLlegado;   /* the place it goes to, where it got (POS_* or an index in posiciones) */
  Entidad *posiciones;             /* its places (orientation, x, y, height; no sprite) */
  void (*piensa)(struct PersonajeIA *);
  /* monks: the face (two frames) over the habit */
  int esMonje, datosCara[2], animacionTraje;
  Fotograma animMonje[8];
  int soloSprite;                  /* only its sprite is updated (Malaquias dying: Malaquias::avanzaAnimacionOMueve) */          /* its frames: the face (frames 0-3 one way, 4-7 the other) */
} PersonajeIA;

void ia_init(PersonajeIA *c, Sprite *s, const Fotograma *anim, int n);
void ia_run(PersonajeIA *c);       /* think, move along the commands, find a new path when they're done */
void ia_modifica_orientacion(PersonajeIA *c, int oriDeseada);
void ia_avanza_posicion(PersonajeIA *c, int dif1, int dif2, int avX, int avY);
void ia_reinicia_buffer(PersonajeIA *c);
void ia_descarta(PersonajeIA *c);
void ia_escribe(PersonajeIA *c, unsigned comandos, int bits);
int  ia_esta_cerca(PersonajeIA *c, Personaje *otro);
int  ia_si_ha_llegado_avanza(PersonajeIA *c);

/* the monks: their face addresses, the habit animation */
extern Fotograma ANIM_MONJE[8];
void monje_init(PersonajeIA *c, Sprite *s, int cara);
void monje_cara(PersonajeIA *c, int cara);   /* Berengario changes face (to Bernardo... in disguise) */
/* draws a monk's sprite: the face's 10 lines, then the habit (sprites.c calls it) */
const uint8_t *monje_linea(const Sprite *s, int linea, int x);

#endif
