/*
 * ABADIA47 - the path finder. See buscador.h.
 * C translation of VIGASOCO's Abadia driver (BuscadorRutas.cpp, FijarOrientacion.cpp) by Manuel Abadia, (c) 2003-2005
 * the VIGASOCO Project Team - VIGASOCO's licence (LICENSE), credits in NOTICE.
 *
 * The tables are the game's own, used in place as the Amstrad does (VIGASOCO had copies):
 *   0x05cd, 0x067d, 0x0685  each floor's rooms (entry (Y << 4) | X): bits 0-3 the sides that are closed, 4/5 stairs
 *                           up/down, 6/7 the search's marks
 *   0x3c67                  for each of the 6 doors that matter, (room, side bits) pairs ending in 0xff: a closed
 *                           door closes those sides (the routine at 0x3ea4)
 * A search is breadth first, a level of the stack at a time (0xffff ends a level), as the game's.
 */
#include <stdlib.h>
#include <string.h>
#include "motor.h"
#include "personaje.h"
#include "ia.h"
#include "entidades.h"
#include "logica.h"
#include "buscador.h"

#define LGTUD_BUFFER 0x600             /* entries (32 bits): VIGASOCO's 6 KB buffer */

Buscador buscador;
static uint8_t *roms;
static int32_t *buffer;
static int posPila, posProcesadoPila;
static Entidad alternativas[5];
static const int planta_dir[3] = { 0x05cd, 0x067d, 0x0685 };
static const int despOrientacion[4][2] = { { +2, 0 }, { 0, -2 }, { -2, 0 }, { 0, +2 } };
static const int posDestinoOrientacion[4][2] = { { 22, 12 }, { 12, 2 }, { 2, 12 }, { 12, 22 } };

#define HAB(planta, i) roms[planta_dir[planta] + ((i) & 0xff)]
#define ALT(y, x) buscador.rej->bufAlturas[y][x]

int buscador_init(uint8_t *r) {
  roms = r;
  memset(&buscador, 0, sizeof buscador);
  buscador.rej = &buscador.rejilla;
  if (!buffer) buffer = malloc(LGTUD_BUFFER * sizeof *buffer);
  return buffer ? 0 : -1;
}

void buscador_free(void) { free(buffer); buffer = NULL; }

/* ------------------------------------------------------------------ the stack */
static void push(int a, int b) { if (posPila < LGTUD_BUFFER) buffer[posPila++] = (int32_t)(((b & 0xffff) << 16) | (a & 0xffff)); }
static void pop(int *a, int *b) {
  if (posPila > 0) posPila--;
  int32_t v = buffer[posPila];
  *a = (int16_t)(v & 0xffff); *b = (int16_t)((v >> 16) & 0xffff);
}
static void elem(int i, int *a, int *b) { int32_t v = buffer[i]; *a = (int16_t)(v & 0xffff); *b = (int16_t)((v >> 16) & 0xffff); }
static void push_inv(int *i, int a) { if (*i >= 0) buffer[(*i)--] = a & 0xffff; }
static void pop_inv(int *i, int *a) { (*i)++; *a = (int16_t)(buffer[*i] & 0xffff); }

/* ------------------------------------------------------------------ doors in the room tables (0x3ea4) */
void buscador_modifica_puertas(int mascara) {
  mascara &= logica.mascaraPuertas;
  int d = 0x3c67;
  for (int i = 0; i < 6; i++, mascara >>= 1) {
    for (int guard = 0; guard < 8 && roms[d] != 0xff; guard++, d += 2) {
      int hab = roms[d], lados = roms[d + 1];
      if (mascara & 1) roms[0x05cd + hab] &= (uint8_t)~lados;    /* it may go through: the sides open */
      else roms[0x05cd + hab] |= (uint8_t)lados;
    }
    d++;
  }
}

/* ------------------------------------------------------------------ in a room */
int buscador_es_destino(int x, int y, int altura, int base, int buscando) {
  if (x < 1 || y < 1 || x > 23 || y > 23) return 0;
  altura &= 0x3f;
  int dif = base - altura + 1;
  if (dif < 0 || dif >= 3) return 0;
  if (altura != (ALT(y, x - 1) & 0x3f)) {
    dif = (ALT(y, x - 1) & 0x3f) - altura + 1;
    if (dif < 0 || dif >= 3) return 0;
    if (altura != (ALT(y - 1, x) & 0x3f)) return 0;
    if (dif != (ALT(y - 1, x - 1) & 0x3f) - altura + 1) return 0;
  } else {
    dif = (ALT(y - 1, x) & 0x3f) - altura + 1;
    if (dif < 0 || dif >= 3) return 0;
    if (dif != (ALT(y - 1, x - 1) & 0x3f) - altura + 1) return 0;
  }
  ALT(y, x) |= 0x80;
  if (!buscando) return 1;
  if (ALT(y, x) & 0x40) { ALT(y, x) &= 0x7f; return 1; }
  push(x, y);
  return 0;
}

static int es_destino3(int x, int y, int base) {
  if (x < 0 || y < 0 || x > 23 || y > 23) return 0;
  int a = ALT(y, x);
  if (a & 0x80) return 0;
  return buscador_es_destino(x, y, a, base, 1);
}

static int busca_comun(void) {
  for (int i = 0; i < 24; i++) { ALT(i, 0) |= 0x80; ALT(i, 23) |= 0x80; ALT(0, i) |= 0x80; ALT(23, i) |= 0x80; }
  buscador.nivelRecursion = 1;
  posPila = 0;
  push(buscador.posXIni, buscador.posYIni);
  ALT(buscador.posYIni, buscador.posXIni) |= 0x80;
  push(-1, -1);
  posProcesadoPila = 0;
  for (;;) {
    int x, y;
    if (posProcesadoPila >= posPila) return 0;
    elem(posProcesadoPila++, &x, &y);
    if (x == -1 && y == -1) {
      if (posProcesadoPila == posPila) return 0;
      push(-1, -1);
      buscador.nivelRecursion++;
      continue;
    }
    int h = ALT(y, x) & 0x0f;
    if (es_destino3(x + 1, y, h)) { buscador.posXFinal = x + 1; buscador.posYFinal = y; buscador.oriFinal = IZQUIERDA; return 1; }
    if (es_destino3(x, y - 1, h)) { buscador.posXFinal = x; buscador.posYFinal = y - 1; buscador.oriFinal = ARRIBA; return 1; }
    if (es_destino3(x - 1, y, h)) { buscador.posXFinal = x - 1; buscador.posYFinal = y; buscador.oriFinal = DERECHA; return 1; }
    if (es_destino3(x, y + 1, h)) { buscador.posXFinal = x; buscador.posYFinal = y + 1; buscador.oriFinal = ABAJO; return 1; }
  }
}

int buscador_busca_en_pantalla(int xd, int yd) {
  ALT(yd, xd) |= 0x40;
  int r = busca_comun();
  buscador.posXFinal = xd; buscador.posYFinal = yd;
  return r;
}

static int busca_si_alcanzable(int xd, int yd) {
  int base = ALT(yd, xd) & 0x0f;
  if (base >= 0x0e) return 0;
  if (!buscador_es_destino(xd, yd, base, base, 0)) return 0;
  ALT(yd, xd) &= 0x7f;
  ALT(yd, xd) |= 0x40;
  int r = busca_comun();
  buscador.posXFinal = xd; buscador.posYFinal = yd;
  return r;
}

void buscador_limpia_bits(void) { for (int j = 0; j < 24; j++) for (int i = 0; i < 24; i++) ALT(j, i) &= 0x3f; }

/* ------------------------------------------------------------------ room to room */
static int es_pantalla_destino(int x, int y, int planta, int mascara, int lado) {
  if (x < 0 || x > 0x10 || y < 0 || y > 0x10) return 0;
  int h = HAB(planta, (y << 4) | x);
  if (h & lado) return 0;
  if (h & mascara) return 1;
  if (!(h & 0x80)) { push(x, y); HAB(planta, (y << 4) | x) |= 0x80; }
  return 0;
}

static int busca_pantalla_m(int planta, int mascara) {
  posPila = 0;
  push(buscador.posXIni, buscador.posYIni);
  HAB(planta, (buscador.posYIni << 4) | buscador.posXIni) |= 0x80;
  push(-1, -1);
  posProcesadoPila = 0;
  for (;;) {
    int x, y;
    if (posProcesadoPila >= posPila) return 0;
    elem(posProcesadoPila++, &x, &y);
    if (x == -1 && y == -1) { if (posProcesadoPila == posPila) return 0; push(-1, -1); continue; }
    if (es_pantalla_destino(x + 1, y, planta, mascara, 0x04)) { buscador.posXFinal = x + 1; buscador.posYFinal = y; buscador.oriFinal = IZQUIERDA; return 1; }
    if (es_pantalla_destino(x, y - 1, planta, mascara, 0x08)) { buscador.posXFinal = x; buscador.posYFinal = y - 1; buscador.oriFinal = ARRIBA; return 1; }
    if (es_pantalla_destino(x - 1, y, planta, mascara, 0x01)) { buscador.posXFinal = x - 1; buscador.posYFinal = y; buscador.oriFinal = DERECHA; return 1; }
    if (es_pantalla_destino(x, y + 1, planta, mascara, 0x02)) { buscador.posXFinal = x; buscador.posYFinal = y + 1; buscador.oriFinal = ABAJO; return 1; }
  }
}

static int busca_pantalla(int xd, int yd, int planta) {
  HAB(planta, (yd << 4) | xd) |= 0x40;
  return busca_pantalla_m(planta, 0x40);
}

static void limpia_bits_planta(int planta) { for (int i = 0; i < 0x100; i++) HAB(planta, i) &= 0x3f; }

/* ------------------------------------------------------------------ the heights a character sees */
static int esta_cerca(int c1, int c2, int *d) { *d = (c1 >> 4) - (c2 >> 4); if (*d < 0) *d = -*d; return *d <= 1; }

static void marca_rejilla(Rejilla *r, Personaje *p, int valor) {
  int x, y;
  if (!rejilla_central(r, &p->e, &x, &y)) return;
  r->bufAlturas[y][x] = (uint8_t)((r->bufAlturas[y][x] & 0x0f) | valor);
  if (!p->enDesnivel) {
    r->bufAlturas[y][x - 1] = (uint8_t)((r->bufAlturas[y][x - 1] & 0x0f) | valor);
    r->bufAlturas[y - 1][x] = (uint8_t)((r->bufAlturas[y - 1][x] & 0x0f) | valor);
    r->bufAlturas[y - 1][x - 1] = (uint8_t)((r->bufAlturas[y - 1][x - 1] & 0x0f) | valor);
  }
}

static void marca_puerta(Rejilla *r, Puerta *p) {
  static const int d[4][2] = { { +1, 0 }, { 0, -1 }, { -1, 0 }, { 0, +1 } };
  int x, y;
  if (!rejilla_central(r, &p->e, &x, &y)) return;
  for (int i = 0; i < 3; i++) {
    if (x >= 0 && x < 24 && y >= 0 && y < 24) r->bufAlturas[y][x] = 0x0f;
    x += d[p->e.orientacion][0]; y += d[p->e.orientacion][1];
  }
}

static void genera_alturas(PersonajeIA *c) {
  Rejilla *r = buscador.rej;
  Personaje *g = logica.personajes[0];
  rejilla_rellena(r, &c->p.e);
  int cerca = 0, dx = 0, dy = 0;
  if (esta_cerca(g->e.posX, c->p.e.posX, &dx) && esta_cerca(g->e.posY, c->p.e.posY, &dy) &&
      motor_altura_base_planta(g->e.altura) == motor_altura_base_planta(c->p.e.altura)) cerca = 1;
  if (!cerca) {
    if (!esta_cerca(motor.posXPantalla, c->p.e.posX, &dx)) return;
    if (!esta_cerca(motor.posYPantalla, c->p.e.posY, &dy)) return;
    if (motor.alturaBasePantalla != motor_altura_base_planta(c->p.e.altura)) return;
  }
  int primero = (dx == 0 && dy == 0) ? 0 : 1;
  for (int i = primero; i < logica.numPersonajes; i++)
    if (logica.personajes[i] && logica.personajes[i] != &c->p) marca_rejilla(r, logica.personajes[i], 0x10);
  for (int i = 0; i < NUM_PUERTAS; i++) if (puertas[i].estaAbierta) marca_puerta(r, &puertas[i]);
  marca_rejilla(r, &c->p, 0);
}

/* the positions on a room's side to go out by (FijarOrientacion) */
static void fija_pos(int ori) {
  static const int f[4][4] = { { 20, 4, 0, 1 }, { 4, 3, 1, 0 }, { 3, 4, 0, 1 }, { 4, 20, 1, 0 } };
  int x = f[ori][0], y = f[ori][1];
  for (int i = 0; i < 16; i++, x += f[ori][2], y += f[ori][3]) ALT(y, x) |= 0x40;
}

/* ------------------------------------------------------------------ the path, as commands */
static void reconstruye(PersonajeIA *c) {
  Personaje *p = &c->p;
  posPila = posProcesadoPila;
  int xd, yd;
  pop(&xd, &yd);
  int pos2 = LGTUD_BUFFER - 1;
  push_inv(&pos2, -1);
  push_inv(&pos2, buscador.posXFinal);
  push_inv(&pos2, buscador.posYFinal);
  push_inv(&pos2, buscador.oriFinal ^ 2);
  if (buscador.nivelRecursion != 1) {
    for (;;) {
      int x, y, ori;
      do pop(&x, &y); while (!(x == -1 && y == -1) && posPila > 0);
      push_inv(&pos2, xd);
      push_inv(&pos2, yd);
      for (;;) {
        if (posPila <= 0) return;
        pop(&x, &y);
        int dy = y - yd + 1, dx = x - xd + 1;
        if (dy < 0 || dy >= 3 || dx < 0 || dx >= 3) continue;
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
      push_inv(&pos2, ori);
      if (buscador.posXIni == x && buscador.posYIni == y) break;
    }
  }
  int llego = 1;
  for (int guard = 0; guard < 400; guard++) {
    if (llego) {
      int od, d1, d2, ax, ay;
      pop_inv(&pos2, &od);
      if (p->enDesnivel && ((p->e.orientacion ^ od) & 1)) p->giradoEnDesnivel = !p->giradoEnDesnivel;
      if (p->e.orientacion != od) { ia_modifica_orientacion(c, od); p->e.orientacion = od; }
      if (!rejilla_avance(buscador.rej, &p->e, p->enDesnivel, &d1, &d2, &ax, &ay)) return;
      ia_avanza_posicion(c, d1, d2, ax, ay);
    } else pos2++;
    if (pos2 + 3 >= LGTUD_BUFFER || (int16_t)(buffer[pos2 + 3] & 0xffff) == -1) return;
    pop_inv(&pos2, &yd);
    pop_inv(&pos2, &xd);
    int xr, yr;
    if (!rejilla_pos(buscador.rej, p->e.posX, p->e.posY, &xr, &yr)) return;
    llego = (xr == xd && yr == yd);
  }
}

static void graba_comandos(PersonajeIA *c) {
  Personaje *p = &c->p;
  Entidad e = p->e;
  int en = p->enDesnivel, gi = p->giradoEnDesnivel, ba = p->bajando;
  ia_reinicia_buffer(c);
  reconstruye(c);
  ia_escribe(c, 0x1000, 12);
  ia_reinicia_buffer(c);
  p->bajando = ba; p->giradoEnDesnivel = gi; p->enDesnivel = en;
  p->e.orientacion = e.orientacion; p->e.altura = e.altura; p->e.posY = e.posY; p->e.posX = e.posX;
}

static int camino_a_posicion_si_alcanzable(PersonajeIA *c, int xd, int yd);

static int fin_camino(PersonajeIA *c, int encontrado) {
  buscador_limpia_bits();
  if (encontrado) { buscador.generadoCamino = 1; graba_comandos(c); return -1; }
  if (++buscador.alternativaActual >= buscador.numAlternativas) return 0;
  Entidad *d = &alternativas[buscador.alternativaActual];
  if (d->posX == c->p.e.posX && d->posY == c->p.e.posY) {
    if (c->p.e.orientacion != d->orientacion) {
      ia_reinicia_buffer(c);
      ia_modifica_orientacion(c, d->orientacion);
      ia_escribe(c, 0x1000, 12);
      ia_reinicia_buffer(c);
    }
    return -3;
  }
  int xd, yd;
  if (!rejilla_pos(buscador.rej, d->posX, d->posY, &xd, &yd)) return 0;
  return camino_a_posicion_si_alcanzable(c, xd, yd);
}

static int camino_a_posicion(PersonajeIA *c, int xd, int yd) {
  if (!rejilla_pos(buscador.rej, c->p.e.posX, c->p.e.posY, &buscador.posXIni, &buscador.posYIni)) return 0;
  return fin_camino(c, buscador_busca_en_pantalla(xd, yd));
}

static int camino_a_posicion_si_alcanzable(PersonajeIA *c, int xd, int yd) {
  if (!rejilla_pos(buscador.rej, c->p.e.posX, c->p.e.posY, &buscador.posXIni, &buscador.posYIni)) return 0;
  return fin_camino(c, busca_si_alcanzable(xd, yd));
}

static int camino_a_pantalla(PersonajeIA *c, int planta) {
  int ok = busca_pantalla(c->p.e.posX >> 4, c->p.e.posY >> 4, planta);
  limpia_bits_planta(planta);
  if (!ok) return 0;
  genera_alturas(c);
  fija_pos(buscador.oriFinal);
  buscador.numAlternativas = buscador.alternativaActual + 1;
  return camino_a_posicion(c, posDestinoOrientacion[buscador.oriFinal][0], posDestinoOrientacion[buscador.oriFinal][1]);
}

int buscador_busca_camino(PersonajeIA *c, Entidad *d) {
  Personaje *o = &c->p;
  if (buscador.contadorAnimGuillermo & 1) return -2;
  if (buscador.generadoCamino) return -2;
  int bo = motor_altura_base_planta(o->e.altura), planta = motor_planta(bo);
  int bd = motor_altura_base_planta(d->altura);
  if (bo != bd) {                                     /* another floor: to the stairs */
    int mascara = (bo < bd) ? 0x10 : 0x20;
    if (!(HAB(planta, (o->e.posY & 0xf0) | ((o->e.posX >> 4) & 0x0f)) & mascara)) {
      buscador.posXIni = o->e.posX >> 4;
      buscador.posYIni = o->e.posY >> 4;
      int ok = busca_pantalla_m(planta, mascara);
      limpia_bits_planta(planta);
      if (!ok) return 0;
      buscador.posXIni = buscador.posXFinal;
      buscador.posYIni = buscador.posYFinal;
      return camino_a_pantalla(c, planta);
    }
    genera_alturas(c);
    int valor = (bo < bd) ? 0x0d : 0x01;
    for (int j = 0; j < 24; j++) for (int i = 0; i < 24; i++) if (ALT(j, i) == valor) ALT(j, i) |= 0x40;
    buscador.numAlternativas = buscador.alternativaActual + 1;
    return camino_a_posicion(c, 0, 0);
  }
  if (!((d->posX ^ o->e.posX) & 0xf0) && !((d->posY ^ o->e.posY) & 0xf0)) {   /* the same room */
    if (!((d->posX ^ o->e.posX) & 0x0f) && !((d->posY ^ o->e.posY) & 0x0f)) {
      if (o->e.orientacion != d->orientacion) {
        ia_reinicia_buffer(c);
        ia_modifica_orientacion(c, d->orientacion);
        ia_escribe(c, 0x1000, 12);
        ia_reinicia_buffer(c);
      }
      return -3;
    }
    genera_alturas(c);
    int xd, yd;
    if (!rejilla_pos(buscador.rej, d->posX, d->posY, &xd, &yd)) return 0;
    return camino_a_posicion_si_alcanzable(c, xd, yd);
  }
  buscador.posXIni = d->posX >> 4;
  buscador.posYIni = d->posY >> 4;
  return camino_a_pantalla(c, planta);
}

/* ------------------------------------------------------------------ each frame, for each thinking character */
static void alternativa(Entidad *pos, int ori, int oldOri) {
  Entidad *a = &alternativas[buscador.numAlternativas];
  a->posX = pos->posX + despOrientacion[ori][0];
  a->posY = pos->posY + despOrientacion[ori][1];
  a->altura = pos->altura;
  a->orientacion = (ori ^ 2) | oldOri;
  int x, y;
  if (rejilla_central(&motor.rejilla, pos, &x, &y)) {
    int h = motor.rejilla.bufAlturas[y][x] & 0xef;
    int rel = pos->altura - motor_altura_base_planta(pos->altura);
    int dif = rel - h + 1;
    if (!(dif >= 0) && dif <= 5) return;              /* as VIGASOCO (and the game) */
  }
  if (buscador.numAlternativas < 5) buscador.numAlternativas++;
}

void buscador_genera_acciones(PersonajeIA *c) {
  if (!c->pensarNuevoMovimiento) {
    if (!logica.hayMovimiento) ia_descarta(c);
    return;
  }
  if (!buscador.seBuscaRuta) return;
  buscador.numAlternativas = 0;
  buscador.alternativaActual = 0;
  int oriIni = 0, oldOri = 0;
  Entidad *dest = 0;
  switch (c->aDondeVa) {
  case POS_GUILLERMO: dest = &logica.personajes[0]->e; oriIni = dest->orientacion; break;
  case POS_ABAD:      dest = &logica.personajes[3]->e; oriIni = dest->orientacion; break;
  case POS_LIBRO:     dest = &objetos[0].e; oriIni = dest->orientacion; break;
  case POS_PERGAMINO: dest = &objetos[3].e; oriIni = dest->orientacion; break;
  default:
    if (!c->posiciones || c->aDondeVa < 0) return;
    alternativas[0] = c->posiciones[c->aDondeVa];
    dest = &alternativas[0];
    oldOri = dest->orientacion;
    buscador.numAlternativas = 1;
    break;
  }
  Entidad d = *dest;
  for (int i = 0; i < 4; i++) alternativa(&d, (oriIni + i) & 3, oldOri);
  if (buscador.numAlternativas > 0 && buscador_busca_camino(c, &alternativas[0]) == -3)
    c->aDondeHaLlegado = c->aDondeVa;
}
