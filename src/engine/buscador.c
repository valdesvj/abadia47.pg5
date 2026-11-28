/*
 * ABADIA47 - the path finder. See buscador.h.
 * C translation of VIGASOCO's Abadia driver (BuscadorRutas.cpp, FijarOrientacion.cpp) by Manuel Abadia, (c)
 * 2003-2005 the VIGASOCO Project Team - VIGASOCO's licence (LICENSE), credits in NOTICE.
 *
 * Two breadth-first searches, as the game: between rooms on the floor's map (each room's exits as 4 bits: bit set,
 * no way out that side; 0x10 stairs up, 0x20 stairs down), and between positions in the room's height grid (a
 * character fits where its 4 positions differ by 1 at most). The way found is walked back from the end and written
 * as commands into the character's buffer. The search's stack is the sprite mixer's buffer, as in VIGASOCO.
 */
#include <stdlib.h>
#include <string.h>
#include "buscador.h"
#include "entidades.h"
#include "logica.h"

Buscador buscador;

/* the abbey's floors: the exits of each of their 16x16 rooms (VIGASOCO's table) */
static const uint8_t habitaciones_ini[3][256] = {
  {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x00, 0x08, 0x08, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x08, 0x08, 0x00, 0x08, 0x08, 0x08, 0x09, 0x07, 0x0d, 0x07, 0x07, 0x0c, 0x00, 0x00, 0x00,
    0x01, 0x1e, 0x03, 0x0d, 0x06, 0x0a, 0x0a, 0x0b, 0x0c, 0x02, 0x08, 0x08, 0x03, 0x04, 0x00, 0x00,
    0x00, 0x03, 0x04, 0x0a, 0x01, 0x0e, 0x0a, 0x0a, 0x02, 0x08, 0x0a, 0x0a, 0x01, 0x04, 0x00, 0x00,
    0x00, 0x01, 0x05, 0x0f, 0x05, 0x06, 0x03, 0x07, 0x05, 0x07, 0x06, 0x02, 0x01, 0x04, 0x00, 0x00,
    0x00, 0x09, 0x04, 0x02, 0x01, 0x0c, 0x07, 0x05, 0x05, 0x05, 0x04, 0x08, 0x09, 0x04, 0x00, 0x00,
    0x01, 0x1e, 0x08, 0x00, 0x08, 0x1b, 0x05, 0x05, 0x05, 0x05, 0x04, 0x08, 0x09, 0x04, 0x00, 0x00,
    0x00, 0x02, 0x03, 0x0c, 0x0a, 0x0a, 0x01, 0x0d, 0x05, 0x0d, 0x05, 0x06, 0x02, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x02, 0x02, 0x03, 0x0c, 0x0a, 0x00, 0x0a, 0x09, 0x06, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x03, 0x05, 0x06, 0x02, 0x02, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x0d, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  },
  {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x08, 0x08, 0x00, 0x08, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x01, 0x2e, 0x03, 0x0d, 0x06, 0x1b, 0x0d, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x03, 0x04, 0x0a, 0x01, 0x0e, 0x0a, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x01, 0x05, 0x0f, 0x05, 0x06, 0x03, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x09, 0x04, 0x0a, 0x01, 0x0c, 0x01, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x01, 0x2e, 0x09, 0x0f, 0x0c, 0x2b, 0x05, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x02, 0x03, 0x0c, 0x0a, 0x0a, 0x01, 0x0d, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  },
  {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x08, 0x08, 0x00, 0x08, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x01, 0x0e, 0x03, 0x0d, 0x06, 0x2b, 0x0d, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x03, 0x04, 0x0a, 0x01, 0x0e, 0x0a, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x01, 0x05, 0x0f, 0x05, 0x06, 0x03, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x09, 0x04, 0x0a, 0x01, 0x0c, 0x01, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x01, 0x0e, 0x09, 0x0f, 0x0c, 0x0b, 0x05, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x02, 0x03, 0x0c, 0x0a, 0x0a, 0x01, 0x0d, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  },
};

/* the doors between rooms: room, the side closed when the door can't be used, the room behind it, its side */
static const uint8_t habitacionesPuerta[6][4] = {
  { 0x35, 0x01, 0x36, 0x04 },                          /* the abbot's room */
  { 0x1b, 0x08, 0x2b, 0x02 },                          /* the monks' room */
  { 0x56, 0x08, 0x66, 0x02 },                          /* Severino's room */
  { 0x29, 0x01, 0x2a, 0x04 },                          /* from the cells to the church */
  { 0x27, 0x01, 0x28, 0x04 },                          /* the passage behind the kitchen */
  { 0x75, 0x01, 0x76, 0x04 },                          /* the left wing of the abbey */
};
static const int despOrientacion[4][2] = { { +2, 0 }, { 0, -2 }, { -2, 0 }, { 0, +2 } };
static const int posDestinoOrientacion[4][2] = { { 22, 12 }, { 12, 2 }, { 2, 12 }, { 12, 22 } };

const uint8_t *buscador_mapa_vigasoco(int planta) { return habitaciones_ini[planta]; }   /* for the tests */

static uint8_t (*habitaciones)[256];                   /* heap: the doors and the search change it */
static Rejilla *rejilla_propia;
static int32_t *pila;                                  /* the sprite mixer's buffer */
static int lgtudPila, posPila, posProcesadoPila;
static Entidad alternativas[5];

uint8_t *sprites_buffer(void);                         /* sprites.c */
#define BUFFER_PILA 8192

int buscador_init(void) {
  if (!habitaciones) habitaciones = malloc(sizeof habitaciones_ini);
  if (!rejilla_propia) rejilla_propia = calloc(1, sizeof *rejilla_propia);
  if (!habitaciones || !rejilla_propia || !sprites_buffer()) return -1;
  pila = (int32_t *)sprites_buffer();
  lgtudPila = BUFFER_PILA / 4;
  buscador_reinicia();
  return 0;
}

void buscador_free(void) {
  free(habitaciones); habitaciones = NULL;
  free(rejilla_propia); rejilla_propia = NULL;
}

void buscador_reinicia(void) {
  memcpy(habitaciones, habitaciones_ini, sizeof habitaciones_ini);
  memset(&buscador, 0, sizeof buscador);
  buscador.rejilla = rejilla_propia;
}

/* ------------------------------------------------------------------ the stack */
static void push(int a, int b) {
  if (posPila >= lgtudPila) return;
  pila[posPila++] = (int32_t)(((uint32_t)(b & 0xffff) << 16) | (uint32_t)(a & 0xffff));
}
static void desempaqueta(int32_t v, int *a, int *b) { *a = (int16_t)(v & 0xffff); *b = (int16_t)((v >> 16) & 0xffff); }
static void pop(int *a, int *b) { if (posPila > 0) posPila--; desempaqueta(pila[posPila], a, b); }
static void elem(int pos, int *a, int *b) { desempaqueta(pila[pos], a, b); }
static void push_inv(int *pos, int a) { if (*pos < 0) return; pila[*pos] = a & 0xffff; (*pos)--; }
static void pop_inv(int *pos, int *a) { (*pos)++; *a = (int16_t)(pila[*pos] & 0xffff); }

/* ------------------------------------------------------------------ the doors */
void buscador_modifica_puertas(int mascara) {
  mascara &= logica.mascaraPuertas;
  for (int i = 0; i < 6; i++) {
    for (int j = 0; j < 2; j++) {
      uint8_t *h = &habitaciones[0][habitacionesPuerta[i][2 * j]];
      if (mascara & 1) *h &= (uint8_t)~habitacionesPuerta[i][2 * j + 1];
      else *h |= habitacionesPuerta[i][2 * j + 1];
    }
    mascara >>= 1;
  }
}

/* ------------------------------------------------------------------ in a room */
static int destino_busqueda(int x, int y, int alturaBase) {
  int a = buscador.rejilla->bufAlturas[y][x];
  if (a & 0x80) return 0;                              /* explored */
  return buscador_es_posicion_destino(x, y, a, alturaBase, 1);
}

int buscador_es_posicion_destino(int x, int y, int altura, int alturaBase, int buscando) {
  uint8_t (*b)[24] = buscador.rejilla->bufAlturas;
  altura &= 0x3f;
  int d = alturaBase - altura + 1;
  if (d < 0 || d >= 3) return 0;
  if (altura != (b[y][x - 1] & 0x3f)) {
    d = (b[y][x - 1] & 0x3f) - altura + 1;
    if (d < 0 || d >= 3) return 0;
    if (altura != (b[y - 1][x] & 0x3f)) return 0;
    if (d != (b[y - 1][x - 1] & 0x3f) - altura + 1) return 0;
  } else {
    d = (b[y - 1][x] & 0x3f) - altura + 1;
    if (d < 0 || d >= 3) return 0;
    if (d != (b[y - 1][x - 1] & 0x3f) - altura + 1) return 0;
  }
  b[y][x] |= 0x80;                                     /* explored */
  if (!buscando) return 1;
  if (b[y][x] & 0x40) { b[y][x] &= 0x7f; return 1; }  /* the goal */
  push(x, y);
  return 0;
}

static int busca_en_pantalla_comun(void) {
  uint8_t (*b)[24] = buscador.rejilla->bufAlturas;
  for (int i = 0; i < 24; i++) { b[i][0] |= 0x80; b[i][23] |= 0x80; b[0][i] |= 0x80; b[23][i] |= 0x80; }
  buscador.nivelRecursion = 1;
  posPila = 0;
  push(buscador.posXIni, buscador.posYIni);
  b[buscador.posYIni][buscador.posXIni] |= 0x80;
  push(-1, -1);
  posProcesadoPila = 0;
  for (;;) {
    int x, y;
    if (posProcesadoPila >= lgtudPila) return 0;
    elem(posProcesadoPila++, &x, &y);
    if (x == -1 && y == -1) {
      if (posProcesadoPila == posPila) return 0;
      push(-1, -1);
      buscador.nivelRecursion++;
      continue;
    }
    int h = b[y][x] & 0x0f;
    if (destino_busqueda(x + 1, y, h)) { buscador.posXFinal = x + 1; buscador.posYFinal = y; buscador.oriFinal = IZQUIERDA; return 1; }
    if (destino_busqueda(x, y - 1, h)) { buscador.posXFinal = x; buscador.posYFinal = y - 1; buscador.oriFinal = ARRIBA; return 1; }
    if (destino_busqueda(x - 1, y, h)) { buscador.posXFinal = x - 1; buscador.posYFinal = y; buscador.oriFinal = DERECHA; return 1; }
    if (destino_busqueda(x, y + 1, h)) { buscador.posXFinal = x; buscador.posYFinal = y + 1; buscador.oriFinal = ABAJO; return 1; }
  }
}

int buscador_busca_en_pantalla(int xd, int yd) {
  buscador.rejilla->bufAlturas[yd][xd] |= 0x40;
  int r = busca_en_pantalla_comun();
  buscador.posXFinal = xd; buscador.posYFinal = yd;
  return r;
}

static int busca_en_pantalla_si_alcanzable(int xd, int yd) {
  uint8_t *a = &buscador.rejilla->bufAlturas[yd][xd];
  int base = *a & 0x0f;
  if (base >= 0x0e) return 0;
  if (!buscador_es_posicion_destino(xd, yd, base, base, 0)) return 0;
  *a &= 0x7f; *a |= 0x40;
  int r = busca_en_pantalla_comun();
  buscador.posXFinal = xd; buscador.posYFinal = yd;
  return r;
}

void buscador_limpia_bits_en_pantalla(void) {
  for (int j = 0; j < 24; j++) for (int i = 0; i < 24; i++) buscador.rejilla->bufAlturas[j][i] &= 0x3f;
}

/* ------------------------------------------------------------------ between rooms */
static int es_pantalla_destino(int x, int y, int planta, int mascara, int lado) {
  if (x < 0 || x > 0x10 || y < 0 || y > 0x10) return 0;
  int i = (y << 4) | x;
  if (i > 0xff) return 0;
  uint8_t *h = &habitaciones[planta][i];
  if ((*h & lado) == 0) {
    if (*h & mascara) return 1;
    if (!(*h & 0x80)) { push(x, y); *h |= 0x80; }
  }
  return 0;
}

static int busca_pantalla(int planta, int mascara) {
  posPila = 0;
  push(buscador.posXIni, buscador.posYIni);
  habitaciones[planta][((buscador.posYIni << 4) | buscador.posXIni) & 0xff] |= 0x80;
  push(-1, -1);
  posProcesadoPila = 0;
  for (;;) {
    int x, y;
    if (posProcesadoPila >= lgtudPila) return 0;
    elem(posProcesadoPila++, &x, &y);
    if (x == -1 && y == -1) {
      if (posProcesadoPila == posPila) return 0;
      push(-1, -1);
      continue;
    }
    if (es_pantalla_destino(x + 1, y, planta, mascara, 0x04)) { buscador.posXFinal = x + 1; buscador.posYFinal = y; buscador.oriFinal = IZQUIERDA; return 1; }
    if (es_pantalla_destino(x, y - 1, planta, mascara, 0x08)) { buscador.posXFinal = x; buscador.posYFinal = y - 1; buscador.oriFinal = ARRIBA; return 1; }
    if (es_pantalla_destino(x - 1, y, planta, mascara, 0x01)) { buscador.posXFinal = x - 1; buscador.posYFinal = y; buscador.oriFinal = DERECHA; return 1; }
    if (es_pantalla_destino(x, y + 1, planta, mascara, 0x02)) { buscador.posXFinal = x; buscador.posYFinal = y + 1; buscador.oriFinal = ABAJO; return 1; }
  }
}

static int busca_pantalla_a(int xd, int yd, int planta) {
  habitaciones[planta][((yd << 4) | xd) & 0xff] |= 0x40;
  return busca_pantalla(planta, 0x40);
}

static void limpia_bits_pantalla(int planta) {
  for (int i = 0; i < 0x100; i++) habitaciones[planta][i] &= 0x3f;
}

/* ------------------------------------------------------------------ the commands for the way found */
static void reconstruye_camino(Personaje *p) {
  Rejilla *r = buscador.rejilla;
  posPila = posProcesadoPila;
  int xd, yd;
  pop(&xd, &yd);
  int p2 = lgtudPila - 1;
  push_inv(&p2, -1);                                   /* the end of the moves */
  push_inv(&p2, buscador.posXFinal);
  push_inv(&p2, buscador.posYFinal);
  push_inv(&p2, buscador.oriFinal ^ 2);
  if (buscador.nivelRecursion != 1) {
    int x, y, ori = 0;
    for (int guarda = 0; guarda < 2048; guarda++) {
      do { pop(&x, &y); } while (!(x == -1 && y == -1) && posPila > 0);
      push_inv(&p2, xd);
      push_inv(&p2, yd);
      for (;;) {
        if (posPila <= 0) return;
        pop(&x, &y);
        int dy = y - yd + 1;
        if (dy < 0 || dy >= 3) continue;
        int dx = x - xd + 1;
        if (dx < 0 || dx >= 3) continue;
        switch (4 * dx + dy) {
        case 1: ori = DERECHA; break;
        case 6: ori = ABAJO; break;
        case 9: ori = IZQUIERDA; break;
        case 4: ori = ARRIBA; break;
        default: continue;
        }
        break;
      }
      xd = x; yd = y;
      push_inv(&p2, ori);
      if (buscador.posXIni == x && buscador.posYIni == y) break;
    }
  }
  /* from the start to the end: turns and steps, as the character will do them */
  int llego = 1;
  for (int guarda = 0; guarda < 2048; guarda++) {
    if (llego) {
      int ori;
      pop_inv(&p2, &ori);
      if (p->enDesnivel && ((p->e.orientacion ^ ori) & 1)) p->giradoEnDesnivel = !p->giradoEnDesnivel;
      if (p->e.orientacion != ori) { ia_modifica_orientacion(p, ori); p->e.orientacion = ori; }
      int d1 = 0, d2 = 0, ax = 0, ay = 0;
      rejilla_avance(r, &p->e, p->enDesnivel, -1, &d1, &d2, &ax, &ay);
      ia_avanza_posicion(p, d1, d2, ax, ay);
    } else p2++;
    if (p2 + 3 >= lgtudPila || (int16_t)(pila[p2 + 3] & 0xffff) == -1) return;
    pop_inv(&p2, &yd);
    pop_inv(&p2, &xd);
    int gx, gy;
    rejilla_pos(r, p->e.posX, p->e.posY, &gx, &gy);
    llego = gx == xd && gy == yd;
  }
}

static void graba_comandos_camino(Personaje *p) {
  Personaje o = *p;
  ia_reinicia_buffer(p);
  reconstruye_camino(p);
  ia_escribe_comandos(p, 0x1000, 12);
  ia_reinicia_buffer(p);
  p->bajando = o.bajando; p->giradoEnDesnivel = o.giradoEnDesnivel; p->enDesnivel = o.enDesnivel;
  p->e = o.e;
}

static void gira_y_espera(Personaje *p, int ori) {
  if (p->e.orientacion == ori) return;
  ia_reinicia_buffer(p);
  ia_modifica_orientacion(p, ori);
  ia_escribe_comandos(p, 0x1000, 12);                  /* a moment still */
  ia_reinicia_buffer(p);
}

static int genera_camino_a_posicion_si_alcanzable(Personaje *p, int xd, int yd);

static int comprueba_fin_camino(Personaje *p, int encontrado) {
  buscador_limpia_bits_en_pantalla();
  if (encontrado) {
    buscador.generadoCamino = 1;
    graba_comandos_camino(p);
    return -1;
  }
  buscador.alternativaActual++;
  if (buscador.alternativaActual >= buscador.numAlternativas) return 0;
  const Entidad *d = &alternativas[buscador.alternativaActual];
  if (d->posX == p->e.posX && d->posY == p->e.posY) { gira_y_espera(p, d->orientacion); return -3; }
  int xd = 0, yd = 0;
  rejilla_pos(buscador.rejilla, d->posX, d->posY, &xd, &yd);
  return genera_camino_a_posicion_si_alcanzable(p, xd, yd);
}

static int genera_camino_a_posicion(Personaje *p, int xd, int yd) {
  rejilla_pos(buscador.rejilla, p->e.posX, p->e.posY, &buscador.posXIni, &buscador.posYIni);
  return comprueba_fin_camino(p, buscador_busca_en_pantalla(xd, yd));
}

static int genera_camino_a_posicion_si_alcanzable(Personaje *p, int xd, int yd) {
  rejilla_pos(buscador.rejilla, p->e.posX, p->e.posY, &buscador.posXIni, &buscador.posYIni);
  if (xd < 1 || xd >= 23 || yd < 1 || yd >= 23) return comprueba_fin_camino(p, 0);
  return comprueba_fin_camino(p, busca_en_pantalla_si_alcanzable(xd, yd));
}

static int cerca(int c1, int c2, int *dist) {
  *dist = (c1 >> 4) - (c2 >> 4);
  if (*dist < 0) *dist = -*dist;
  return *dist <= 1;
}

/* the heights of the character's room in the path finder's grid, with the characters and open doors near */
static void genera_alturas_pantalla(Personaje *p) {
  Rejilla *r = buscador.rejilla;
  rejilla_rellena(r, &p->e);
  Personaje *g = personajes[GUILLERMO];
  int dx = 0, dy = 0, gcerca = 0;
  if (cerca(g->e.posX, p->e.posX, &dx) && cerca(g->e.posY, p->e.posY, &dy) &&
      motor_altura_base_planta(g->e.altura) == motor_altura_base_planta(p->e.altura)) gcerca = 1;
  if (!gcerca) {
    if (!cerca(motor.posXPantalla, p->e.posX, &dx)) return;
    if (!cerca(motor.posYPantalla, p->e.posY, &dy)) return;
    if (motor.alturaBasePantalla != motor_altura_base_planta(p->e.altura)) return;
  }
  int primero = (dx == 0 && dy == 0) ? 0 : 1;
  for (int i = primero; i < NUM_PERSONAJES; i++) if (personajes[i] != p) pers_marca(personajes[i], r, 0x10);
  for (int i = 0; i < NUM_PUERTAS; i++) if (puertas[i].estaAbierta) puerta_marca(&puertas[i], r, 0x0f);
  pers_marca(p, r, 0);
}

/* the way to the next room towards (posXIni, posYIni) on the floor: in the room, to the side it leaves by */
static int genera_camino_a_pantalla(Personaje *p, int planta) {
  int ok = busca_pantalla_a(p->e.posX >> 4, p->e.posY >> 4, planta);
  limpia_bits_pantalla(planta);
  if (!ok) return 0;
  genera_alturas_pantalla(p);
  static const int fija[4][4] = { { 20, 4, 0, 1 }, { 4, 3, 1, 0 }, { 3, 4, 0, 1 }, { 4, 20, 1, 0 } };
  const int *f = fija[buscador.oriFinal];
  for (int i = 0, x = f[0], y = f[1]; i < 16; i++, x += f[2], y += f[3]) buscador.rejilla->bufAlturas[y][x] |= 0x40;
  buscador.numAlternativas = buscador.alternativaActual + 1;
  return genera_camino_a_posicion(p, posDestinoOrientacion[buscador.oriFinal][0],
                                  posDestinoOrientacion[buscador.oriFinal][1]);
}

int buscador_busca_camino(Personaje *o, const Entidad *d) {
  if (buscador.contadorAnimGuillermo & 1) return -2;
  if (buscador.generadoCamino) return -2;
  int baseO = motor_altura_base_planta(o->e.altura), planta = motor_planta(baseO);
  int baseD = motor_altura_base_planta(d->altura);
  if (baseO != baseD) {                                /* another floor: the stairs */
    int mascara = baseO < baseD ? 0x10 : 0x20;
    int con = habitaciones[planta][(o->e.posY & 0xf0) | ((o->e.posX >> 4) & 0x0f)];
    if (!(con & mascara)) {
      buscador.posXIni = o->e.posX >> 4; buscador.posYIni = o->e.posY >> 4;
      int ok = busca_pantalla(planta, mascara);
      limpia_bits_pantalla(planta);
      if (!ok) return 0;
      buscador.posXIni = buscador.posXFinal; buscador.posYIni = buscador.posYFinal;
      return genera_camino_a_pantalla(o, planta);
    }
    genera_alturas_pantalla(o);
    int valor = baseO < baseD ? 0x0d : 0x01;           /* the stairs' ends in this room are the goal */
    for (int j = 0; j < 24; j++) for (int i = 0; i < 24; i++)
      if (buscador.rejilla->bufAlturas[j][i] == valor) buscador.rejilla->bufAlturas[j][i] |= 0x40;
    buscador.numAlternativas = buscador.alternativaActual + 1;
    return genera_camino_a_posicion(o, 0, 0);
  }
  if (((d->posX ^ o->e.posX) & 0xf0) == 0 && ((d->posY ^ o->e.posY) & 0xf0) == 0) {   /* the same room */
    if (((d->posX ^ o->e.posX) & 0x0f) == 0 && ((d->posY ^ o->e.posY) & 0x0f) == 0) {
      gira_y_espera(o, d->orientacion);
      return -3;                                       /* there */
    }
    genera_alturas_pantalla(o);
    int xd = 0, yd = 0;
    rejilla_pos(buscador.rejilla, d->posX, d->posY, &xd, &yd);
    return genera_camino_a_posicion_si_alcanzable(o, xd, yd);
  }
  buscador.posXIni = d->posX >> 4; buscador.posYIni = d->posY >> 4;
  return genera_camino_a_pantalla(o, planta);
}

/* ------------------------------------------------------------------ where the character wants to go */
static void genera_alternativa(const Entidad *pos, int ori, int oldOri) {
  Entidad *a = &alternativas[buscador.numAlternativas];
  a->posX = pos->posX + despOrientacion[ori][0];
  a->posY = pos->posY + despOrientacion[ori][1];
  a->altura = pos->altura;
  a->orientacion = (ori ^ 2) | oldOri;
  int x, y;
  if (rejilla_central(&motor.rejilla, (Entidad *)pos, &x, &y)) {
    int dest = motor.rejilla.bufAlturas[y][x] & 0xef;
    int rel = pos->altura - motor_altura_base_planta(pos->altura);
    int dif = rel - dest + 1;
    if (!(dif >= 0) && (dif <= 5)) return;             /* as VIGASOCO */
  }
  if (buscador.numAlternativas < 5) buscador.numAlternativas++;
}

void buscador_genera_acciones(Personaje *p) {
  if (!p->pensarNuevoMovimiento) {
    if (!logica.hayMovimiento) ia_descartar_movimientos(p);
    return;
  }
  if (!buscador.seBuscaRuta) return;
  buscador.numAlternativas = 0;
  buscador.alternativaActual = 0;
  int oriIni = 0, oldOri = 0;
  const Entidad *d;
  switch (p->aDondeVa) {
  case POS_GUILLERMO: d = &personajes[GUILLERMO]->e; oriIni = d->orientacion; break;
  case POS_ABAD:      d = &personajes[ABAD]->e; oriIni = d->orientacion; break;
  case POS_LIBRO:     d = &objetos[0].e; oriIni = d->orientacion; break;
  case POS_PERGAMINO: d = &objetos[3].e; oriIni = d->orientacion; break;
  default:
    alternativas[0] = p->posiciones[p->aDondeVa];
    d = &alternativas[0];
    oldOri = d->orientacion;
    buscador.numAlternativas = 1;
    break;
  }
  Entidad destino = *d;
  for (int i = 0; i < 4; i++) genera_alternativa(&destino, (oriIni + i) & 3, oldOri);
  if (buscador.numAlternativas > 0 && buscador_busca_camino(p, &alternativas[0]) == -3)
    p->aDondeHaLlegado = p->aDondeVa;
}
