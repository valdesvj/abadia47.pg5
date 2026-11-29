/*
 * ABADIA47 - the graphics engine: the room the camera shows, the camera's turn, the height grid. See motor.h.
 * C translation of VIGASOCO's Abadia driver (MotorGrafico.cpp, RejillaPantalla.cpp, TransformacionesCamara.cpp) by
 * Manuel Abadia, (c) 2003-2005 the VIGASOCO Project Team - VIGASOCO's licence (LICENSE), credits in NOTICE.
 *
 * The abbey's three floors are maps of 16x16 rooms in the game's data, read where the game's code reads them
 * (0x2255 the ground floor, 0x22e5 the first, 0x22ed the second; an entry is (Y << 4) | X, a room number); each
 * floor's heights are lists of blocks from 0x18a00, 0x18f00, 0x19080.
 */
#include <string.h>
#include "cpc.h"
#include "generador.h"
#include "motor.h"

Motor motor;
static uint8_t *roms;

const int tablaDespOri[4][2] = { { +1, 0 }, { 0, -1 }, { -1, 0 }, { 0, +1 } };
static const int mapa_planta[3] = { 0x2255, 0x22e5, 0x22ed };
static const int alturas_planta[3] = { 0x18a00, 0x18f00, 0x19080 };

int motor_init(uint8_t *r) {
  roms = r;
  memset(&motor, 0, sizeof motor);
  motor.hayQueRedibujar = 1;
  motor.pantallaIluminada = 1;
  motor.posXPantalla = motor.posYPantalla = -1;        /* the first check always finds a new room */
  return gen_init(r);
}

/* ------------------------------------------------------------------ floors and the camera */
int motor_altura_base_planta(int a) {
  if (a < 0x0d) return 0x00;                           /* ground floor 0x00-0x0c */
  if (a >= 0x18) return 0x16;                          /* second floor 0x18- */
  return 0x0b;                                         /* first floor 0x0d-0x17 */
}

int motor_planta(int base) { return base == 0x00 ? 0 : base == 0x0b ? 1 : 2; }

int motor_orientacion_camara(int o) { return (o - motor.oriCamara) & 3; }

static void camara(int *x, int *y) {                   /* the 4 camera turns */
  int t;
  switch (motor.oriCamara) {
  case 1: t = *y; *y = *x; *x = 40 - t; break;
  case 2: *x = 40 - *x; *y = 40 - *y; break;
  case 3: t = *x; *x = *y; *y = 40 - t; break;
  default: break;
  }
}

int motor_coord_camara(Entidad *e, int *posXPant, int *posYPant) {
  int x = e->posX - (motor.posXPantalla - 12);
  int y = e->posY - (motor.posYPantalla - 12);
  int h = e->altura - motor.alturaBasePantalla;
  if (x < 0 || x >= 40 || y < 0 || y >= 40) return -1;
  if (motor_altura_base_planta(e->altura) != motor.alturaBasePantalla) return -1;
  camara(&x, &y);
  e->sprite->posXLocal = x;
  e->sprite->posYLocal = y;
  int py = x + y - h;
  if (py < 0) return -1;
  py -= 6;
  if (py < 8 || py >= 58) return -1;
  *posYPant = 4 * (py + 1);
  int px = 2 * (x - y) + 80 - 40;
  if (px < 0 || px >= 80) return -1;
  *posXPant = px;
  int prof = x + y - 16;
  return prof < 0 ? 0 : prof;
}

int motor_cambio_pantalla(Entidad *p, int forzar) {
  int cambio = 0;
  if ((p->posX & 0xf0) != motor.posXPantalla) { cambio = 1; motor.posXPantalla = p->posX & 0xf0; }
  if ((p->posY & 0xf0) != motor.posYPantalla) { cambio = 1; motor.posYPantalla = p->posY & 0xf0; }
  int base = motor_altura_base_planta(p->altura);
  if (base != motor.alturaBasePantalla) { cambio = 1; motor.alturaBasePantalla = base; }
  if (!cambio && !forzar) return 0;
  motor.hayQueRedibujar = 1;
  motor.pantallaIluminada = 1;
  if (motor_planta(motor.alturaBasePantalla) == 2 && motor.posXPantalla >= 0x20) {   /* the dark library */
    if (motor.posXPantalla != 0x20) motor.pantallaIluminada = 0;
    else motor.pantallaIluminada = motor.posYPantalla == 0x60;                     /* the mirror's room */
  }
  motor.numPantalla = roms[mapa_planta[motor_planta(motor.alturaBasePantalla)] +
                           (motor.posYPantalla | (motor.posXPantalla >> 4 & 0x0f))];
  rejilla_rellena(&motor.rejilla, p);
  int xs = motor.posXPantalla >> 4 & 1, ys = motor.posYPantalla >> 4 & 1;
  motor.oriCamara = (xs << 1) | (xs ^ ys);
  return 1;
}

void motor_dibuja_pantalla(void) {
  if (!motor.hayQueRedibujar) return;
  gen_limpia(motor.pantallaIluminada ? 0 : 3);
  gen_genera(roms + gen_dir_pantalla(motor.numPantalla) + 1);
  if (motor.pantallaIluminada) gen_dibuja(0);
  motor.hayQueRedibujar = 0;
}

void motor_dibuja_sprites(void) {
  if (!motor.pantallaIluminada) {                      /* a dark room: only what Adso's lamp lights */
    for (int i = 0; i < motor.numSprites; i++) if (motor.sprites[i]->esVisible) motor.sprites[i]->haCambiado = 0;
    if (motor.luz && motor.luzVisible) { motor.luz->esVisible = 1; motor.luz->haCambiado = 1; motor.luz->profundidad = 0x3c; }
  }
  sprites_mezcla(motor.sprites, motor.numSprites);
}

/* ------------------------------------------------------------------ the height grid */
static void fija_altura(Rejilla *r, int x, int y, int h) {
  y -= r->minPosY; x -= r->minPosX;
  if (y < 0 || y >= 24 || x < 0 || x >= 24) return;
  r->bufAlturas[y][x] = (uint8_t)h;
}

void rejilla_rellena(Rejilla *r, Entidad *e) {
  memset(r->bufAlturas, 0, sizeof r->bufAlturas);
  r->minPosX = (e->posX & 0xf0) - 4;
  r->minPosY = (e->posY & 0xf0) - 4;
  r->minAltura = motor_altura_base_planta(e->altura);
  const uint8_t *d = roms + alturas_planta[motor_planta(r->minAltura)];
  static const int incr[4][2] = { { 1, 0 }, { 0, -1 }, { -1, 0 }, { 0, 1 } };
  while (*d != 0xff) {
    int tipo = d[0];
    if ((tipo & 7) == 0 || (tipo & 7) >= 6) break;
    int lx = d[3], ly = d[4];
    if (!(tipo & 8)) { ly = lx & 0x0f; lx = lx >> 4 & 0x0f; }      /* 4-byte entries: the lengths in nibbles */
    int h = tipo >> 4 & 0x0f, x = d[1], y = d[2];
    d += (tipo & 8) ? 5 : 4;
    lx++; ly++;
    int dx = x - r->minPosX, dy = y - r->minPosY;
    if (dx < 0 ? -dx >= lx : dx >= 24) continue;                    /* outside the grid */
    if (dy < 0 ? -dy >= ly : dy >= 24) continue;
    if ((tipo & 7) != 5) {                                            /* slopes */
      for (int j = 0; j < ly; j++) {
        int h0 = h;
        for (int i = 0; i < lx; i++) { fija_altura(r, x + i, y + j, h); h += incr[(tipo & 7) - 1][0]; }
        h = h0 + incr[(tipo & 7) - 1][1];
      }
    } else {                                                          /* a flat block, clipped */
      if (dx < 0) { x = 0; lx = (dx + lx > 24) ? 24 : lx + dx; }
      else { x = dx; if (dx + lx > 24) lx -= dx + lx - 24; }
      if (dy < 0) { y = 0; ly = (dy + ly > 24) ? 24 : ly + dy; }
      else { y = dy; if (dy + ly > 24) ly -= dy + ly - 24; }
      for (int j = 0; j < ly; j++) for (int i = 0; i < lx; i++) r->bufAlturas[y + j][x + i] = (uint8_t)h;
    }
  }
}

int rejilla_pos(Rejilla *r, int posX, int posY, int *rx, int *ry) {
  *rx = posX - r->minPosX;
  if (*rx < 2 || *rx >= 22) return 0;
  *ry = posY - r->minPosY;
  if (*ry < 2 || *ry >= 22) return 0;
  return 1;
}

int rejilla_central(Rejilla *r, Entidad *e, int *rx, int *ry) {
  if (motor_altura_base_planta(e->altura) != r->minAltura) return 0;
  return rejilla_pos(r, e->posX, e->posY, rx, ry);
}

/* the height differences of the two positions ahead, and the step; 0 if off the grid. ini: where the 4x4 area
   starts (4 on the floor, 6 on a slope, 0 one step further: obtenerAlturaPosicionesAvance2) */
int rejilla_avance_ini(Rejilla *r, Entidad *e, int ini, int enDesnivel, int *dif1, int *dif2, int *avX, int *avY);

int rejilla_avance(Rejilla *r, Entidad *e, int enDesnivel, int *dif1, int *dif2, int *avX, int *avY) {
  return rejilla_avance_ini(r, e, enDesnivel ? 6 : 4, enDesnivel, dif1, dif2, avX, avY);
}

int rejilla_avance_ini(Rejilla *r, Entidad *e, int ini, int enDesnivel, int *dif1, int *dif2, int *avX, int *avY) {
  static const int calc[4][8] = {
    {  0, +1,  -1,  0,  +1, -2,  +2, -1 },
    { +1,  0,   0, +1,  -2, -2,  -1, -2 },
    {  0, -1,  +1,  0,  -2, +1,  -2, +1 },
    { -1,  0,   0, -1,  +1, +1,  +1, +2 },
  };
  if (motor_altura_base_planta(e->altura) != r->minAltura) return 0;
  int local = e->altura - motor_altura_base_planta(e->altura), x, y;
  if (!rejilla_central(r, e, &x, &y)) return 0;
  const int *c = calc[e->orientacion];
  x += c[ini]; y += c[ini + 1];
  for (int j = 0; j < 4; j++) {
    int ox = x, oy = y;
    for (int i = 0; i < 4; i++) {
      int a = (x >= 0 && x < 24 && y >= 0 && y < 24) ? r->bufAlturas[y][x] : 0;
      r->bufCalculoAvance[j][i] = (a < 0x10) ? a - local : (a & 0x30);
      x += c[0]; y += c[1];
    }
    x = ox + c[2]; y = oy + c[3];
  }
  if (!enDesnivel) {
    *dif1 = r->bufCalculoAvance[0][1];
    *dif2 = r->bufCalculoAvance[0][2];
    if (*dif1 != *dif2) *dif1 = 2;                      /* not the same height: can't go */
  } else {
    *dif1 = r->bufCalculoAvance[1][1];
    *dif2 = r->bufCalculoAvance[0][1];
  }
  *avX = tablaDespOri[e->orientacion][0];
  *avY = tablaDespOri[e->orientacion][1];
  return 1;
}
