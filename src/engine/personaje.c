/*
 * ABADIA47 - the characters. See personaje.h.
 * C translation of VIGASOCO's Abadia driver (Personaje.cpp, PersonajeConIA.cpp, Monje.cpp, Guillermo.cpp, the
 * animation tables of Adso.cpp) by Manuel Abadia, (c) 2003-2005 the
 * VIGASOCO Project Team - VIGASOCO's licence (LICENSE), credits in NOTICE. The Amstrad's frames: addresses of the
 * graphics in the game's memory (the driver's original CPC table).
 *
 * A character stands on 4 grid positions, or on 1 on a slope; it moves every other frame (the frames between
 * only advance its walk), climbing or going down one height at a time.
 *
 * A character that thinks moves by commands written as bits into its buffer of actions (by the path finder, or by
 * Adso keeping out of Guillermo's way): 1 advance; 01x turn; 001x climb or go down; 0000 restart the buffer (or, on
 * a slope, advance); 0001 think again. A move that can't be done is undone.
 */
#include "plat.h"
#include "personaje.h"
#include "logica.h"
#include "buscador.h"

Personaje *personajes[NUM_PERSONAJES];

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

/* the monks' frames: the face's address is the monk's (datosCara), the habit comes after 10 lines (sprites.c) */
const Fotograma ANIM_MONJE[8] = {
  { 0, 5, 0x22 }, { 0, 5, 0x24 }, { 0, 5, 0x22 }, { 0, 5, 0x22 },
  { 0, 5, 0x21 }, { 0, 5, 0x23 }, { 0, 5, 0x21 }, { 0, 5, 0x21 },
};

const Fotograma ANIM_ADSO[8] = {
  { 0xa78a, 5, 0x20 }, { 0xa6ea, 5, 0x20 }, { 0xa78a, 5, 0x20 }, { 0xa82a, 5, 0x1f },
  { 0xa8c5, 4, 0x1e }, { 0xa93d, 4, 0x1e }, { 0xa8c5, 4, 0x1e }, { 0xa9b5, 4, 0x1e },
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
  p->incrPosY = 2;
  p->avanzaAnimacionOMueve = pers_avanza_animacion_o_mueve;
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

/* calculaFotograma (Personaje, Monje) */
static Fotograma fotograma(Personaje *p) {
  int ori = motor_orientacion_camara(p->e.orientacion);
  int n = ((((ori + 1) & 2) << 1) | p->contadorAnimacion) % p->numFotogramas;
  Fotograma f = p->animacion[n];
  if (p->esMonje) {
    p->e.sprite->animacionTraje = (ori << 2) | p->contadorAnimacion;
    f.dirGfx = p->datosCara[(n & 4) ? 1 : 0];
  }
  return f;
}

static void animacion(Personaje *p, const Fotograma *f, int prof) {
  Sprite *s = p->e.sprite;
  s->esVisible = 1; s->haCambiado = 1; s->profundidad = prof;
  int ori = motor_orientacion_camara(p->e.orientacion);
  if (((ori >> 1) & 1) ^ (p->flipX ? 1 : 0)) p->flipX = !p->flipX;   /* facing left on screen: mirrored */
  s->despGfx = f->dirGfx + (p->flipX ? p->despFlipX : 0);
  s->ancho = f->ancho; s->alto = f->alto;
  logica.hayMovimiento = 1;
}

void pers_visible(Personaje *p, int px, int py, int prof) {
  pos_pant_sprite(p, px, py);
  Fotograma f = fotograma(p);
  animacion(p, &f, prof);
}

void pers_actualiza_sprite(Personaje *p) {
  int px, py, prof = motor_coord_camara(&p->e, &px, &py);
  if (prof != -1) pers_visible(p, px, py, prof);
  else if (p->e.sprite->esVisible) {                   /* it left the screen */
    p->e.sprite->desaparece = 1; p->e.sprite->haCambiado = 1; p->e.sprite->profundidad = 0;
  }
  logica.hayMovimiento = 1;
}

void pers_avanza_animacion(Personaje *p) {
  p->contadorAnimacion = (p->contadorAnimacion + 1) & 3;
  pers_actualiza_sprite(p);
}

void pers_avanza_animacion_o_mueve(Personaje *p) {
  if (p->contadorAnimacion & 1) pers_avanza_animacion(p);
  else p->ejecutaMovimiento(p);
}

void pers_mueve(Personaje *p) {
  sprite_prepara_cambio(p->e.sprite);
  pers_marca(p, &motor.rejilla, 0);
  p->avanzaAnimacionOMueve(p);
  pers_marca(p, &motor.rejilla, p->valorPosicion);
}

void pers_incrementa(Personaje *p, int ax, int ay) { p->e.posX += ax; p->e.posY += ay; }
int  pers_cambio_centro(Personaje *p) { return p->e.orientacion == ABAJO || p->e.orientacion == IZQUIERDA; }

void pers_trata_de_avanzar(Personaje *p, int d1, int d2, int ax, int ay) {
  p->bajando = 0;
  if (!p->enDesnivel) {                                /* on 4 positions */
    if (d1 == 1) { p->e.altura++; p->enDesnivel = 1; }
    else if (d1 == -1) { p->e.altura--; p->enDesnivel = 1; p->bajando = 1; }
    else if (d1 != 0) return;                          /* a step too high */
    pers_incrementa(p, ax, ay);
    if (d1 != 0 && pers_cambio_centro(p)) pers_incrementa(p, ax, ay);
    pers_avanza_animacion(p);
  } else {                                             /* on a slope, 1 position */
    if (d2 == 0x10 || d2 == 0x20) return;              /* someone there */
    if (!p->giradoEnDesnivel) {
      if (d1 == 1) p->e.altura++;
      else if (d1 == -1) { p->e.altura--; p->bajando = 1; }
      else return;
      if (d1 == d2) {                                  /* off the slope */
        p->enDesnivel = 0;
        pers_incrementa(p, ax, ay);
        if (!pers_cambio_centro(p)) pers_incrementa(p, ax, ay);
      } else pers_incrementa(p, ax, ay);
      pers_avanza_animacion(p);
    } else {                                           /* across the slope */
      if ((pers_cambio_centro(p) ? d2 : d1) != 0) return;
      pers_incrementa(p, ax, ay);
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

void pers_marca(Personaje *p, Rejilla *r, int valor) {
  int x, y;
  if (!rejilla_central(r, &p->e, &x, &y)) return;
  uint8_t (*b)[24] = r->bufAlturas;
  b[y][x] = (uint8_t)((b[y][x] & 0x0f) | valor);
  if (!p->enDesnivel) {
    b[y][x - 1] = (uint8_t)((b[y][x - 1] & 0x0f) | valor);
    b[y - 1][x] = (uint8_t)((b[y - 1][x] & 0x0f) | valor);
    b[y - 1][x - 1] = (uint8_t)((b[y - 1][x - 1] & 0x0f) | valor);
  }
}

/* ------------------------------------------------------------------ Guillermo */
static void guillermo_movimiento(Personaje *p) {
  if (p->estado == 0) {                               /* alive: the controls */
    if (logica.numPersonajeCamara != 0) return;
    if (plat_held(IN_LEFT)) pers_gira(p, 1);
    else if (plat_held(IN_RIGHT)) pers_gira(p, -1);
    else if (plat_held(IN_UP)) {
      int d1, d2, ax, ay;
      if (rejilla_avance(&motor.rejilla, &p->e, p->enDesnivel, -1, &d1, &d2, &ax, &ay))
        pers_trata_de_avanzar(p, d1, d2, ax, ay);
    }
    return;
  }
  if (p->estado == 1) return;                         /* dead, the last state */
  p->estado--;
  if (p->estado == 0x13 && p->incrPosY == 2) {        /* fell in the mirror's trap: into the hole */
    p->e.posX--;
    pers_actualiza_sprite(p);
    return;
  }
  if (p->estado != 1) {                               /* his sprite goes down (or up, dying of the book) */
    p->e.sprite->posYPant += p->incrPosY;
    p->e.sprite->haCambiado = 1;
    logica.hayMovimiento = 1;
  } else p->e.sprite->esVisible = 0;
}

static void guillermo_run(Personaje *p) { pers_mueve(p); }

void guillermo_init(Personaje *p, Sprite *s) {
  pers_init(p, s, ANIM_GUILLERMO, 8);
  p->run = guillermo_run;
  p->ejecutaMovimiento = guillermo_movimiento;
}

/* ------------------------------------------------------------------ the characters that think */
static const uint16_t comandosGirar[4][2] = {
  { 0x8000, 1 },                                       /* advance (never used) */
  { 0x4000, 3 },                                       /* turn right */
  { 0x6c00, 6 },                                       /* turn left twice */
  { 0x6000, 3 },                                       /* turn left */
};
static const uint16_t comandosAvanzar[5][2] = {
  { 0x8000, 2 },                                       /* on 1 position: advance across, or climb */
  { 0x2000, 4 },                                       /* climb (onto 1 position) */
  { 0xc000, 2 },                                       /* go down (on 1 position) */
  { 0x3000, 4 },                                       /* go down (onto 1 position) */
  { 0x8000, 1 },                                       /* advance (on 4 positions) */
};
static const int distanciasOri[4][4] = {
  { 6, 24, 6, 12 }, { 6, 12, 12, 24 }, { 12, 24, 6, 12 }, { 6, 12, 6, 24 },
};
static int guardado[10];

void ia_init(Personaje *p, Sprite *s, const Fotograma *anim) {
  pers_init(p, s, anim, 8);
  p->run = ia_run;
  p->ejecutaMovimiento = ia_ejecuta_movimiento;
  p->aDondeHaLlegado = -6;
  p->esMonje = anim == ANIM_MONJE;
  if (p->esMonje) s->tipo = SPR_MONJE;
}

void ia_run(Personaje *p) {
  buscador.seBuscaRuta = 1;
  p->piensa(p);
  buscador_modifica_puertas(p->mascarasPuertasBusqueda);
  pers_mueve(p);
  buscador_genera_acciones(p);
}

static void graba_estado(Personaje *p) {
  int *b = guardado;
  b[0] = p->e.orientacion; b[1] = p->e.posX; b[2] = p->e.posY; b[3] = p->e.altura;
  b[4] = p->bajando; b[5] = p->enDesnivel; b[6] = p->giradoEnDesnivel;
  b[7] = p->numBitAcciones; b[8] = p->accionActual; b[9] = p->posAcciones;
}

static void carga_estado(Personaje *p) {
  int *b = guardado;
  p->e.orientacion = b[0]; p->e.posX = b[1]; p->e.posY = b[2]; p->e.altura = b[3];
  p->bajando = b[4]; p->enDesnivel = b[5]; p->giradoEnDesnivel = b[6];
  p->numBitAcciones = b[7]; p->accionActual = b[8]; p->posAcciones = b[9];
}

static int lee_bit(Personaje *p) {
  if (p->numBitAcciones == 0) {
    if (p->posAcciones >= 0x30) p->posAcciones = 0x2f;            /* never past the buffer */
    p->accionActual = p->bufAcciones[p->posAcciones++];
  }
  int bit = (p->accionActual >> (7 - p->numBitAcciones)) & 1;
  p->numBitAcciones = (p->numBitAcciones + 1) & 7;
  return bit;
}

static int lee_comando(Personaje *p) {
  for (int vueltas = 0; vueltas < 2; vueltas++) {
    if (p->enDesnivel) { if (lee_bit(p)) return lee_bit(p); }
    else if (lee_bit(p)) return 1;
    if (lee_bit(p)) return 2 + lee_bit(p);             /* turn */
    if (lee_bit(p)) return 4 + lee_bit(p);             /* climb or go down */
    if (lee_bit(p)) { p->pensarNuevoMovimiento = 1; return -1; }   /* 0001: think again */
    if (p->enDesnivel) return 0;
    p->posAcciones = 0; p->numBitAcciones = 0;         /* 0000: from the start of the buffer */
    p->pensarNuevoMovimiento = 0;
  }
  p->pensarNuevoMovimiento = 1;                        /* an empty buffer: think again */
  return -1;
}

void ia_ejecuta_movimiento(Personaje *p) {
  if (p->pensarNuevoMovimiento) return;
  graba_estado(p);
  int c = lee_comando(p);
  if (c == -1) return;
  if (c == 3) { pers_gira(p, 1); return; }
  if (c == 2) { pers_gira(p, -1); return; }
  logica.hayMovimiento = 0;
  int d1, d2, ax, ay;
  if (!rejilla_avance(&motor.rejilla, &p->e, p->enDesnivel, -1, &d1, &d2, &ax, &ay)) {
    /* not in the room shown: the move is taken as possible */
    if (!p->enDesnivel) {
      d2 = 0;
      d1 = (c == 1) ? 0 : (c == 5) ? -1 : 1;
    } else if (c == 0) {
      if (p->giradoEnDesnivel) { d1 = 0; d2 = 0; } else { d1 = 1; d2 = 2; }
    } else if (c == 1) { d1 = -1; d2 = -2; }
    else if (c == 4) { d1 = 1; d2 = 1; }
    else { d1 = -1; d2 = -1; }
    ax = tablaDespOri[p->e.orientacion][0];
    ay = tablaDespOri[p->e.orientacion][1];
  }
  pers_trata_de_avanzar(p, d1, d2, ax, ay);
  if (!logica.hayMovimiento) carga_estado(p);         /* it couldn't: as it was */
}

void ia_modifica_orientacion(Personaje *p, int ori) {
  int dif = p->e.orientacion - ori;
  if (dif < 0) { dif = (-dif) ^ 2; if (dif == 0) dif = 2; }
  ia_escribe_comandos(p, comandosGirar[dif][0], comandosGirar[dif][1]);
}

void ia_avanza_posicion(Personaje *p, int d1, int d2, int ax, int ay) {
  int n;
  p->bajando = 0;
  if (!p->enDesnivel) {
    if (d1 == 1) { n = 1; p->e.altura++; p->enDesnivel = 1; }
    else if (d1 == -1) { n = 3; p->e.altura--; p->enDesnivel = 1; p->bajando = 1; }
    else { n = 4; pers_incrementa(p, ax, ay); }
    if (p->enDesnivel) {
      pers_incrementa(p, ax, ay);
      if (pers_cambio_centro(p)) pers_incrementa(p, ax, ay);
    }
  } else {
    n = 0;
    if (p->giradoEnDesnivel) pers_incrementa(p, ax, ay);
    else {
      if (d1 == 1) p->e.altura++;
      else { n = 2; p->e.altura--; p->bajando = 1; }
      if (d1 == d2) {
        n++;
        p->enDesnivel = 0;
        pers_incrementa(p, ax, ay);
        if (!pers_cambio_centro(p)) pers_incrementa(p, ax, ay);
      } else pers_incrementa(p, ax, ay);
    }
  }
  ia_escribe_comandos(p, comandosAvanzar[n][0], comandosAvanzar[n][1]);
}

void ia_reinicia_buffer(Personaje *p) { p->numBitAcciones = 0; p->pensarNuevoMovimiento = 0; p->posAcciones = 0; }

void ia_descartar_movimientos(Personaje *p) {
  p->posAcciones = 0; p->numBitAcciones = 0; p->pensarNuevoMovimiento = 0;
  p->bufAcciones[0] = 0x10;                            /* think again */
}

void ia_escribe_comandos(Personaje *p, unsigned c, int bits) {
  for (int i = 0; i < bits; i++) {
    if (p->numBitAcciones == 8) {
      p->numBitAcciones = 0;
      if (p->posAcciones < 0x30) p->bufAcciones[p->posAcciones] = (uint8_t)p->accionActual;
      p->posAcciones++;
    }
    p->accionActual = ((p->accionActual << 1) | ((c >> 15) & 1)) & 0xff;
    c <<= 1;
    p->numBitAcciones++;
  }
}

int ia_esta_cerca(Personaje *p, Personaje *o) {
  if (motor_altura_base_planta(p->e.altura) != motor_altura_base_planta(o->e.altura)) return 0;
  const int *d = distanciasOri[p->e.orientacion];
  int dist = o->e.posX - p->e.posX + d[0];
  if (dist < 0 || dist >= d[1]) return 0;
  dist = o->e.posY - p->e.posY + d[2];
  if (dist < 0 || dist >= d[3]) return 0;
  return 1;
}

int ia_si_ha_llegado_avanza_estado(Personaje *p) {
  if (p->aDondeHaLlegado != p->aDondeVa) return 0;
  p->estado++;
  return 1;
}
