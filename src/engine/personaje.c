/*
 * ABADIA47 - the characters. See personaje.h.
 * C translation of VIGASOCO's Abadia driver (Personaje.cpp, Guillermo.cpp) by Manuel Abadia, (c) 2003-2005 the
 * VIGASOCO Project Team - VIGASOCO's licence (LICENSE), credits in NOTICE. The Amstrad's frames: addresses of the
 * graphics in the game's memory (the driver's original CPC table).
 *
 * A character stands on 4 grid positions, or on 1 on a slope; it moves every other frame (the frames between
 * only advance its walk), climbing or going down one height at a time.
 */
#include "plat.h"
#include "personaje.h"
#include "logica.h"

/* the sprite's offset by camera, the character's turn on screen and its walk (entries 0-6, x and y) */
static const int difPosAnimCam[4][4][14] = {
  { { 0, 0, -1, -2, -1, +2, -2, 0, +1, +2, 0, 0, 0, -2 }, { 0, 0, -1, +2, +1, +2, 0, +4, -1, +2, -2, +6, -2, 0 },
    { 0, 0, +1, +2, -1, +2, 0, +4, +1, +2, +2, +6, +2, 0 }, { 0, 0, +1, -2, +1, +2, +2, 0, -1, +2, 0, 0, 0, -2 } },
  { { 0, 0, -1, -2, -1, +2, -2, 0, -1, -2, -2, -4, -2, -6 }, { 0, 0, -1, +2, -1, -2, -2, 0, -1, +2, -2, +6, -2, 0 },
    { 0, 0, +1, +2, -1, +2, 0, +4, -1, -2, 0, +2, 0, -4 }, { 0, 0, +1, -2, -1, -2, 0, -4, -1, +2, 0, 0, 0, -2 } },
  { { 0, 0, -1, -2, +1, -2, 0, -4, -1, -2, -2, -4, -2, -6 }, { 0, 0, -1, +2, -1, -2, -2, 0, +1, -2, 0, +2, 0, -3 },
    { 0, 0, +1, +2, +1, -2, +2, 0, -1, -2, 0, +2, 0, -4 }, { 0, 0, +1, -2, -1, -2, 0, -4, +1, -2, +2, -4, +2, -6 } },
  { { 0, 0, -1, -2, +1, -2, 0, -4, +1, +2, 0, 0, 0, -2 }, { 0, 0, -1, +2, +1, +2, 0, +4, +1, -2, 0, +2, 0, -4 },
    { 0, 0, +1, +2, +1, -2, +2, 0, +1, +2, +2, +6, +2, 0 }, { 0, 0, +1, -2, +1, +2, +2, 0, +1, -2, +2, -4, +2, -6 } },
};

const Fotograma ANIM_GUILLERMO[8] = {
  { 0xa3b4, 5, 0x22 }, { 0xa300, 5, 0x24 }, { 0xa3b4, 5, 0x22 }, { 0xa45e, 5, 0x22 },
  { 0xa666, 4, 0x21 }, { 0xa508, 5, 0x23 }, { 0xa666, 4, 0x21 }, { 0xa5b7, 5, 0x21 },
};

void pers_init(Personaje *p, Sprite *s, const Fotograma *anim, int n) {
  *p = (Personaje){ 0 };
  p->e.sprite = s;
  p->despFlipX = 0xc000;
  p->valorPosicion = 0x10;
  p->animacion = anim;
  p->numFotogramas = n;
  p->despX = -2; p->despY = -34;
}

static void pos_pant_sprite(Personaje *p, int px, int py) {
  int entrada = 0;
  if (p->enDesnivel) {
    entrada += 2;
    if (!p->giradoEnDesnivel) {
      entrada += 2;
      if (p->contadorAnimacion & 1) { entrada += 1; if (p->bajando) entrada += 1; }
    } else entrada += p->contadorAnimacion & 1;
  } else entrada += p->contadorAnimacion & 1;
  int ori = motor_orientacion_camara(p->e.orientacion);
  Sprite *s = p->e.sprite;
  s->posXPant = px + p->despX + difPosAnimCam[motor.oriCamara][ori][2 * entrada];
  s->posYPant = py + p->despY + difPosAnimCam[motor.oriCamara][ori][2 * entrada + 1];
  if (!s->esVisible) { s->oldPosXPant = s->posXPant; s->oldPosYPant = s->posYPant; }
}

static const Fotograma *fotograma(Personaje *p) {
  int ori = motor_orientacion_camara(p->e.orientacion);
  int n = (((ori + 1) & 2) << 1) | p->contadorAnimacion;
  return &p->animacion[n % p->numFotogramas];
}

static void animacion(Personaje *p, const Fotograma *f, int prof) {
  Sprite *s = p->e.sprite;
  s->esVisible = 1; s->haCambiado = 1; s->profundidad = prof;
  int ori = motor_orientacion_camara(p->e.orientacion);
  if (((ori >> 1) & 1) ^ (p->flipX ? 1 : 0)) p->flipX = !p->flipX;   /* facing left on screen: mirrored */
  s->despGfx = f->dirGfx + (p->flipX ? p->despFlipX : 0);
  s->ancho = f->ancho; s->alto = f->alto;
  logica.hayMovimiento = 1;                           /* Personaje::actualizaAnimacion */
}

void pers_visible(Personaje *p, int px, int py, int prof) {
  pos_pant_sprite(p, px, py);
  animacion(p, fotograma(p), prof);
}

void pers_actualiza_sprite(Personaje *p) {
  int px, py, prof = motor_coord_camara(&p->e, &px, &py);
  if (prof != -1) pers_visible(p, px, py, prof);
  else if (p->e.sprite->esVisible) {                   /* it left the screen */
    p->e.sprite->desaparece = 1; p->e.sprite->haCambiado = 1; p->e.sprite->profundidad = 0;
  }
  logica.hayMovimiento = 1;                           /* Personaje::actualizaSprite */
}

void pers_avanza_animacion(Personaje *p) {
  p->contadorAnimacion = (p->contadorAnimacion + 1) & 3;
  pers_actualiza_sprite(p);
}

static void incrementa(Personaje *p, int ax, int ay) { p->e.posX += ax; p->e.posY += ay; }
static int cambio_centro(Personaje *p) { return p->e.orientacion == ABAJO || p->e.orientacion == IZQUIERDA; }

void pers_trata_de_avanzar(Personaje *p, int d1, int d2, int ax, int ay) {
  p->bajando = 0;
  if (!p->enDesnivel) {                                /* on 4 positions */
    if (d1 == 1) { p->e.altura++; p->enDesnivel = 1; }
    else if (d1 == -1) { p->e.altura--; p->enDesnivel = 1; p->bajando = 1; }
    else if (d1 != 0) return;                          /* a step too high */
    incrementa(p, ax, ay);
    if (d1 != 0 && cambio_centro(p)) incrementa(p, ax, ay);
    pers_avanza_animacion(p);
  } else {                                             /* on a slope, 1 position */
    if (d2 == 0x10 || d2 == 0x20) return;              /* someone there */
    if (!p->giradoEnDesnivel) {
      if (d1 == 1) p->e.altura++;
      else if (d1 == -1) { p->e.altura--; p->bajando = 1; }
      else return;
      if (d1 == d2) {                                  /* off the slope */
        p->enDesnivel = 0;
        incrementa(p, ax, ay);
        if (!cambio_centro(p)) incrementa(p, ax, ay);
      } else incrementa(p, ax, ay);
      pers_avanza_animacion(p);
    } else {                                           /* across the slope */
      if ((cambio_centro(p) ? d2 : d1) != 0) return;
      incrementa(p, ax, ay);
      pers_avanza_animacion(p);
    }
  }
}

void pers_gira(Personaje *p, int dif) {
  p->contadorAnimacion = 0;
  if (p->enDesnivel) p->giradoEnDesnivel = !p->giradoEnDesnivel;
  p->e.orientacion = (p->e.orientacion + dif) & 3;
  pers_actualiza_sprite(p);
}

void pers_marca(Personaje *p, int valor) {
  int x, y;
  if (!rejilla_central(&motor.rejilla, &p->e, &x, &y)) return;
  uint8_t (*b)[24] = motor.rejilla.bufAlturas;
  b[y][x] = (uint8_t)((b[y][x] & 0x0f) | valor);
  if (!p->enDesnivel) {
    b[y][x - 1] = (uint8_t)((b[y][x - 1] & 0x0f) | valor);
    b[y - 1][x] = (uint8_t)((b[y - 1][x] & 0x0f) | valor);
    b[y - 1][x - 1] = (uint8_t)((b[y - 1][x - 1] & 0x0f) | valor);
  }
}

/* ------------------------------------------------------------------ Guillermo */
static void guillermo_movimiento(Personaje *p) {
  if (p->estado != 0) {                               /* dead (rises) or falling through the mirror's trap */
    if (p->estado == 1) return;
    p->estado--;
    if (p->estado == 0x13 && p->incrPosY == 2) { p->e.posX--; pers_actualiza_sprite(p); return; }
    if (p->estado != 1) {
      p->e.sprite->posYPant += p->incrPosY;
      p->e.sprite->haCambiado = 1;
      logica.hayMovimiento = 1;
    } else p->e.sprite->esVisible = 0;
    return;
  }
  if (logica.numPersonajeCamara != 0) return;         /* the camera follows someone else: no control */
  if (plat_held(IN_LEFT)) pers_gira(p, 1);
  else if (plat_held(IN_RIGHT)) pers_gira(p, -1);
  else if (plat_held(IN_UP)) {
    int d1, d2, ax, ay;
    if (rejilla_avance(&motor.rejilla, &p->e, p->enDesnivel, &d1, &d2, &ax, &ay)) pers_trata_de_avanzar(p, d1, d2, ax, ay);
  }
}

void guillermo_run(Personaje *p) {
  sprite_prepara_cambio(p->e.sprite);
  pers_marca(p, 0);
  if (p->contadorAnimacion & 1) pers_avanza_animacion(p);
  else guillermo_movimiento(p);
  pers_marca(p, p->valorPosicion);
}
