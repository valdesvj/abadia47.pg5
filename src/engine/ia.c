/*
 * ABADIA47 - the characters that think. See ia.h.
 * C translation of VIGASOCO's Abadia driver (PersonajeConIA.cpp, Monje.cpp, SpriteMonje.cpp) by Manuel Abadia,
 * (c) 2003-2005 the VIGASOCO Project Team - VIGASOCO's licence (LICENSE), credits in NOTICE. The Amstrad's own
 * drawing for the monks (the driver's CPC code): the face from its address, the habit's frames from 0xab59.
 *
 * A character's moves are a bit string: 1 = step (on a slope: 1x), 01x = turn, 001x = step up/down, 0000 =
 * start again, 0001 = done (think of a new move).
 */
#include <string.h>
#include "plat.h"
#include "motor.h"
#include "ia.h"
#include "buscador.h"
#include "logica.h"
#include "personajes.h"

static const unsigned comandosGirar[4][2] = { { 0x8000, 1 }, { 0x4000, 3 }, { 0x6c00, 6 }, { 0x6000, 3 } };
static const unsigned comandosAvanzar[5][2] = { { 0x8000, 2 }, { 0x2000, 4 }, { 0xc000, 2 }, { 0x3000, 4 }, { 0x8000, 1 } };
static const int distanciasOri[4][4] = { { 6, 24, 6, 12 }, { 6, 12, 12, 24 }, { 12, 24, 6, 12 }, { 6, 12, 6, 24 } };
static int guardado[10];

Fotograma ANIM_MONJE[8] = {
  { 0, 5, 0x22 }, { 0, 5, 0x24 }, { 0, 5, 0x22 }, { 0, 5, 0x22 },
  { 0, 5, 0x21 }, { 0, 5, 0x23 }, { 0, 5, 0x21 }, { 0, 5, 0x21 },
};

/* the habit's frames: camera-turned orientation << 2 | walk */
static const int despAnimTraje[16] = {
  0xab59 + 0x0082, 0xab59 + 0x0000, 0xab59 + 0x0082, 0xab59 + 0x00fa,
  0xab59 + 0x0262, 0xab59 + 0x0172, 0xab59 + 0x0262, 0xab59 + 0x01ef,
  0x16b59 + 0x0262, 0x16b59 + 0x0172, 0x16b59 + 0x0262, 0x16b59 + 0x01ef,
  0x16b59 + 0x0082, 0x16b59 + 0x0000, 0x16b59 + 0x0082, 0x16b59 + 0x00fa,
};

extern uint8_t *abadia_roms;

void ia_init(PersonajeIA *c, Sprite *s, const Fotograma *anim, int n) {
  memset(c, 0, sizeof *c);
  pers_init(&c->p, s, anim, n);
  c->aDondeHaLlegado = -6;
}

void monje_init(PersonajeIA *c, Sprite *s, int cara) {
  ia_init(c, s, ANIM_MONJE, 8);
  c->esMonje = 1;
  monje_cara(c, cara);
  s->monje = c;
}

void monje_cara(PersonajeIA *c, int cara) {          /* Monje::calculaFotograma: the face for each frame */
  c->datosCara[0] = cara;
  c->datosCara[1] = cara + 0x32;
  for (int i = 0; i < 8; i++) { c->animMonje[i] = ANIM_MONJE[i]; c->animMonje[i].dirGfx = c->datosCara[(i & 4) ? 1 : 0]; }
  c->p.animacion = c->animMonje;
  c->p.numFotogramas = 8;
}

/* a line of a monk's sprite: the first 10 lines are its face, the rest its habit */
const uint8_t *monje_linea(const Sprite *s, int linea, int x) {
  const PersonajeIA *c = s->monje;
  if (linea < 10) return abadia_roms + s->despGfx + linea * s->ancho + x;
  return abadia_roms + despAnimTraje[c->animacionTraje & 15] + (linea - 10) * s->ancho + x;
}

/* ------------------------------------------------------------------ the command bits */
static int lee_bit(PersonajeIA *c) {
  if (c->numBitAcciones == 0) {
    if (c->posAcciones >= 0x30) c->posAcciones = 0x2f;
    c->accionActual = c->bufAcciones[c->posAcciones++];
  }
  int bit = (c->accionActual >> (7 - c->numBitAcciones)) & 1;
  c->numBitAcciones = (c->numBitAcciones + 1) & 7;
  return bit;
}

static int lee_comando(PersonajeIA *c) {
  for (int guard = 0; guard < 4; guard++) {
    if (c->p.enDesnivel) { if (lee_bit(c)) return lee_bit(c); }
    else if (lee_bit(c)) return 1;
    if (lee_bit(c)) return 2 + lee_bit(c);
    if (lee_bit(c)) return 4 + lee_bit(c);
    if (lee_bit(c) == 0) {
      if (c->p.enDesnivel) return 0;
      c->posAcciones = 0; c->numBitAcciones = 0; c->pensarNuevoMovimiento = 0;   /* from the start again */
      continue;
    }
    c->pensarNuevoMovimiento = 1;
    return -1;
  }
  c->pensarNuevoMovimiento = 1;
  return -1;
}

void ia_escribe(PersonajeIA *c, unsigned comandos, int bits) {
  for (int i = 0; i < bits; i++) {
    if (c->numBitAcciones == 8) {
      c->numBitAcciones = 0;
      if (c->posAcciones < 0x30) c->bufAcciones[c->posAcciones++] = (uint8_t)c->accionActual;
    }
    c->accionActual = ((c->accionActual << 1) | ((comandos >> 15) & 1)) & 0xff;
    comandos <<= 1;
    c->numBitAcciones++;
  }
}

void ia_reinicia_buffer(PersonajeIA *c) { c->numBitAcciones = 0; c->pensarNuevoMovimiento = 0; c->posAcciones = 0; }

void ia_descarta(PersonajeIA *c) {
  c->posAcciones = 0; c->numBitAcciones = 0; c->pensarNuevoMovimiento = 0;
  c->bufAcciones[0] = 0x10;                             /* 0001: think again */
}

void ia_modifica_orientacion(PersonajeIA *c, int o) {
  int d = c->p.e.orientacion - o;
  if (d < 0) { d = (-d) ^ 2; if (d == 0) d = 2; }
  ia_escribe(c, comandosGirar[d][0], comandosGirar[d][1]);
}

static void incrementa(Personaje *p, int ax, int ay) { p->e.posX += ax; p->e.posY += ay; }
static int cambio_centro(Personaje *p) { return p->e.orientacion == ABAJO || p->e.orientacion == IZQUIERDA; }

void ia_avanza_posicion(PersonajeIA *c, int d1, int d2, int ax, int ay) {
  Personaje *p = &c->p;
  int n;
  p->bajando = 0;
  if (!p->enDesnivel) {
    if (d1 == 1) { n = 1; p->e.altura++; p->enDesnivel = 1; }
    else if (d1 == -1) { n = 3; p->e.altura--; p->enDesnivel = 1; p->bajando = 1; }
    else { n = 4; incrementa(p, ax, ay); }
    if (p->enDesnivel) { incrementa(p, ax, ay); if (cambio_centro(p)) incrementa(p, ax, ay); }
  } else {
    n = 0;
    if (p->giradoEnDesnivel) incrementa(p, ax, ay);
    else {
      if (d1 == 1) p->e.altura++;
      else { n = 2; p->e.altura--; p->bajando = 1; }
      if (d1 == d2) { n++; p->enDesnivel = 0; incrementa(p, ax, ay); if (!cambio_centro(p)) incrementa(p, ax, ay); }
      else incrementa(p, ax, ay);
    }
  }
  ia_escribe(c, comandosAvanzar[n][0], comandosAvanzar[n][1]);
}

static void graba(PersonajeIA *c) {
  Personaje *p = &c->p;
  int v[10] = { p->e.orientacion, p->e.posX, p->e.posY, p->e.altura, p->bajando, p->enDesnivel, p->giradoEnDesnivel,
                c->numBitAcciones, c->accionActual, c->posAcciones };
  memcpy(guardado, v, sizeof v);
}

static void carga(PersonajeIA *c) {
  Personaje *p = &c->p;
  p->e.orientacion = guardado[0]; p->e.posX = guardado[1]; p->e.posY = guardado[2]; p->e.altura = guardado[3];
  p->bajando = guardado[4]; p->enDesnivel = guardado[5]; p->giradoEnDesnivel = guardado[6];
  c->numBitAcciones = guardado[7]; c->accionActual = guardado[8]; c->posAcciones = guardado[9];
}

/* ------------------------------------------------------------------ a frame */
static void ejecuta_movimiento(PersonajeIA *c) {
  Personaje *p = &c->p;
  if (c->pensarNuevoMovimiento) return;
  graba(c);
  int com = lee_comando(c);
  if (com == -1) return;
  if (com == 3) { pers_gira(p, 1); return; }
  if (com == 2) { pers_gira(p, -1); return; }
  logica.hayMovimiento = 0;
  int d1, d2, ax, ay;
  if (!rejilla_avance(&motor.rejilla, &p->e, p->enDesnivel, &d1, &d2, &ax, &ay)) {
    /* off the room shown: the command says how the floor goes */
    if (!p->enDesnivel) { d2 = 0; d1 = (com == 1) ? 0 : (com == 5) ? -1 : 1; }
    else if (com == 0) { if (p->giradoEnDesnivel) d1 = d2 = 0; else { d1 = 1; d2 = 2; } }
    else if (com == 1) { d1 = -1; d2 = -2; }
    else if (com == 4) { d1 = 1; d2 = 1; }
    else { d1 = -1; d2 = -1; }
    ax = tablaDespOri[p->e.orientacion][0];
    ay = tablaDespOri[p->e.orientacion][1];
  }
  pers_trata_de_avanzar(p, d1, d2, ax, ay);
  if (!logica.hayMovimiento) carga(c);
}

/* Personaje::mueve with the thinking character's move */
void ia_mueve(PersonajeIA *c) {
  Personaje *p = &c->p;
  sprite_prepara_cambio(p->e.sprite);
  pers_marca(p, 0);
  if (c->soloSprite) pers_actualiza_sprite(p);
  else if (p->contadorAnimacion & 1) pers_avanza_animacion(p);
  else ejecuta_movimiento(c);
  pers_marca(p, p->valorPosicion);
  if (c->esMonje) c->animacionTraje = (motor_orientacion_camara(p->e.orientacion) << 2) | p->contadorAnimacion;
}

void ia_run(PersonajeIA *c) {
  buscador.seBuscaRuta = 1;
  if (c->piensa) c->piensa(c);
  buscador_modifica_puertas(c->mascarasPuertasBusqueda);
  ia_mueve(c);
  buscador_genera_acciones(c);
}

int ia_esta_cerca(PersonajeIA *c, Personaje *o) {
  if (motor_altura_base_planta(c->p.e.altura) != motor_altura_base_planta(o->e.altura)) return 0;
  const int *d = distanciasOri[c->p.e.orientacion];
  int x = o->e.posX - c->p.e.posX + d[0], y = o->e.posY - c->p.e.posY + d[2];
  return x >= 0 && x < d[1] && y >= 0 && y < d[3];
}

int ia_si_ha_llegado_avanza(PersonajeIA *c) {
  if (c->aDondeHaLlegado != c->aDondeVa) return 0;
  c->p.estado++;
  return 1;
}
