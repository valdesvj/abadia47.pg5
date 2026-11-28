/*
 * ABADIA47 - the characters: position, animation, walking up and down slopes, turning.
 * C translation of VIGASOCO's Abadia driver (Personaje, Guillermo) by Manuel Abadia - VIGASOCO's licence (LICENSE).
 */
#ifndef ABADIA_PERSONAJE_H
#define ABADIA_PERSONAJE_H
#include "motor.h"

typedef struct { int dirGfx, ancho, alto; } Fotograma;   /* a frame: graphics address, width (x4 pixels), height */

typedef struct Personaje {
  Entidad e;                       /* first: a Personaje is an Entidad */
  int estado, contadorAnimacion;
  int bajando, enDesnivel, giradoEnDesnivel, flipX;
  int despFlipX;                   /* where the mirrored graphics are (made at start by juego.c) */
  int despX, despY;                /* offset to draw it (x4 pixels, pixels) */
  int valorPosicion;               /* what it writes on the height grid where it stands (0x10, Adso 0x20) */
  int objetos, mascaraObjetos, contadorObjetos, permisosPuertas;
  int puedeQuitarObjetos;          /* takes objects from others (the abbot, Bernardo) */
  int incrPosY;
  const Fotograma *animacion;
  int numFotogramas;
} Personaje;

void pers_init(Personaje *p, Sprite *s, const Fotograma *anim, int n);
void pers_visible(Personaje *p, int posXPant, int posYPant, int prof);   /* the camera sees it: position and frame */
void pers_actualiza_sprite(Personaje *p);
void pers_marca(Personaje *p, int valor);
void pers_gira(Personaje *p, int dif);
void pers_trata_de_avanzar(Personaje *p, int dif1, int dif2, int avX, int avY);
void pers_avanza_animacion(Personaje *p);

/* Guillermo: the player's controls (plat.h) turn and walk him */
extern const Fotograma ANIM_GUILLERMO[8];
void guillermo_run(Personaje *p);

#endif
