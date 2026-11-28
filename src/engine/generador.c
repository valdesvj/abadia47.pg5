/*
 * ABADIA47 - the room builder. See generador.h.
 * C translation of VIGASOCO's Abadia driver (GeneradorPantallas.cpp, Comandos.cpp) by Manuel Abadia, (c) 2003-2005
 * the VIGASOCO Project Team - VIGASOCO's licence (LICENSE), credits in NOTICE. The Amstrad's own drawing: the tiles
 * are 16x8 Amstrad mode 1 pixels from the game's data (0x8300, 32 bytes each), mixed with what is under them
 * through and/or masks; tiles 0x80-0xff take the second pair of masks.
 *
 * A room is a list of blocks (0x1c000 on: each room's length, then 3- or 4-byte entries up to 0xff). Each block type
 * is a small program of commands (0xff end, 0xfe/0xfd while, 0xfa end while, 0xf9/0xf8/0xeb draw tiles and move,
 * 0xec call, 0xe4 call keeping the tiles, ...) that places tiles in the 16x20 buffer, each with the depth that will
 * later hide the characters behind it.
 */
#include <stdlib.h>
#include <string.h>
#include "cpc.h"
#include "plat.h"
#include "generador.h"

TileInfo (*gen_tiles)[16];

static uint8_t *roms;
static int mascaras[4][4];       /* and/or masks to mix each ink with the picture */
static int comandos;             /* where the block's commands are being read */
static int datos[17];            /* the block's registers (0x61 ...): 0-11 its tiles, 12-13 its parameters, 14 height,
                                    15-16 its depth in the grid */
static int tile_x, tile_y;       /* where the next tile goes in the buffer (the buffer's centre is 8..23, 8..27) */
static int cambio_coord;         /* a call kept the coordinate system */
static int ops_x[4];             /* the x direction of some operations (flipped by FlipX) */
static int pila[64], pos_pila;

static int dir(int d) { return roms[d] | roms[d + 1] << 8; }

static void push(int v) { if (pos_pila < 64) pila[pos_pila++] = v; }
static int pop(void) { return pos_pila > 0 ? pila[--pos_pila] : 0; }

/* ------------------------------------------------------------------ registers and expressions */
/* an immediate value (< 0x60), the next byte (after 0x82), or a register (0x61-) */
static int lee_dato(int *pos_reg) {
  int d = roms[comandos++];
  if (d < 0x60) return d;
  if (d == 0x82) return roms[comandos++];
  if (d >= 0x70) d ^= ops_x[3];                         /* x flipped: 0x70 and 0x71 swap */
  int pos = d - 0x61;
  if (pos_reg) *pos_reg = pos;
  return datos[pos];
}

static int registro(int reg) {
  if (reg >= 0x70) reg = ops_x[3];
  return datos[reg - 0x61];
}

static void suma_registro(int reg, int delta) {
  if (reg >= 0x70) reg ^= ops_x[3];
  datos[reg - 0x61] += delta;
}

/* adds registers or values until a command (>= 0xc8); 0x84 changes the sign */
static int expresion(int r) {
  for (;;) {
    int op = roms[comandos];
    if (op >= 0xc8) return r;
    if (op == 0x84) { r = -r; comandos++; }
    else r += (int8_t)lee_dato(NULL);
  }
}

/* ------------------------------------------------------------------ the tile buffer */
static void actualiza_tile(int tile, TileInfo *t) {
  int nx = datos[15], ny = datos[16];
  for (int i = 1; i < GEN_NIVELES; i++) {
    int ox = t->profX[i], oy = t->profY[i], ot = t->tile[i];
    /* the new tile is nearer: the one before takes its depth */
    if (nx < ox && ny < oy) { ox = nx; oy = ny; }
    t->profX[i - 1] = (uint8_t)ox; t->profY[i - 1] = (uint8_t)oy; t->tile[i - 1] = (uint8_t)ot;
  }
  t->profX[GEN_NIVELES - 1] = (uint8_t)nx;
  t->profY[GEN_NIVELES - 1] = (uint8_t)ny;
  t->tile[GEN_NIVELES - 1] = (uint8_t)tile;
}

static void graba_tile(int tile) {
  int x = tile_x - 8, y = tile_y - 8;                  /* only the visible part */
  if (x < 0 || x >= 16 || y < 0 || y >= 20) return;
  actualiza_tile(tile, &gen_tiles[y][x]);
}

/* ------------------------------------------------------------------ the commands */
static void interpreta(void);

/* the block's position in the grid's coordinates: X = Ymap + Xmap - 15, Y = Ymap - Xmap + 16 */
static void inicia_bloque(const uint8_t *tiles, int modifica, int altura) {
  if (modifica) for (int i = 0; i < 12; i++) datos[i] = tiles[i];
  if (altura != 0xff) {
    datos[15] = (tile_y + altura / 2) + tile_x - 15;
    datos[16] = (tile_y + altura / 2) - tile_x + 16;
  }
  interpreta();
}

static void call(int modifica) {
  push(tile_x); push(tile_y);
  for (int i = 0; i < 4; i++) push(ops_x[i]);
  for (int i = 12; i <= 16; i++) push(datos[i]);
  int tipo = dir(comandos);
  comandos += 2;
  push(comandos);
  const uint8_t *tiles = roms + dir(tipo);
  comandos = tipo + 2;
  inicia_bloque(tiles, modifica, datos[14]);
  comandos = pop();
  for (int i = 16; i >= 12; i--) datos[i] = pop();
  for (int i = 3; i >= 0; i--) ops_x[i] = pop();
  tile_y = pop(); tile_x = pop();
}

static void hasta_fin_while(void) {
  int prof = 1;
  while (prof > 0) {
    int d = roms[comandos];
    if (d == 0x82) { comandos += 2; continue; }
    if (d == 0xfe || d == 0xfd) prof++;
    else if (d == 0xfa) prof--;
    comandos++;
  }
}

static void while_param(int reg) {
  int n = registro(reg);
  if (n > 0) { push(comandos); push(n); }
  else hasta_fin_while();
}

static void tile_y_mueve(int dx, int dy) {
  for (;;) {
    int num = lee_dato(NULL);
    int d = roms[comandos];
    if (d >= 0xc8) { graba_tile(num); tile_x += dx; tile_y += dy; break; }
    comandos++;
    if (d == 0x80) { graba_tile(num); tile_x += dx; tile_y += dy; }
    else if (d == 0x81) graba_tile(num);
    else {
      int veces = lee_dato(NULL);
      for (int i = 0; i < veces; i++) { graba_tile(num); tile_x += dx; tile_y += dy; }
      if (roms[comandos] >= 0xc8) break;
      comandos++;
    }
  }
}

/* one command; 1 at the block's end */
static int ejecuta(int c) {
  switch (c) {
  case 0xff: {                                          /* end of the block */
    int keep = cambio_coord;
    cambio_coord = 0;
    if (!keep) { ops_x[0] = ops_x[1] = ops_x[2] = 1; ops_x[3] = 0; }
    return 1;
  }
  case 0xfe: while_param(0x6d); break;
  case 0xfd: while_param(0x6e); break;
  case 0xfc: push(tile_x); push(tile_y); break;
  case 0xfb: tile_y = pop(); tile_x = pop(); break;
  case 0xfa: {                                          /* end while */
    int n = pop() - 1;
    if (n > 0) { comandos = pop(); push(comandos); push(n); } else pop();
    break;
  }
  case 0xf9: tile_y_mueve(0, -1); break;
  case 0xf8: tile_y_mueve(ops_x[2], 0); break;
  case 0xf7: {                                          /* a register = an expression */
    int d = roms[comandos], pos = 0;
    lee_dato(&pos);
    int r = expresion(lee_dato(NULL));
    if (d >= 0x70) {
      if (datos[pos] == 0) break;
      if (r > 100) r = 0;
    }
    datos[pos] = r;
    break;
  }
  case 0xf6: tile_y++; break;
  case 0xf5: tile_x += ops_x[0]; break;
  case 0xf4: tile_y--; break;
  case 0xf3: tile_x -= ops_x[1]; break;
  case 0xf2: tile_y += expresion(lee_dato(NULL)); break;
  case 0xf1: tile_x += expresion(lee_dato(NULL)); break;
  case 0xf0: suma_registro(0x6d, 1); break;
  case 0xef: suma_registro(0x6e, 1); break;
  case 0xee: suma_registro(0x6d, -1); break;
  case 0xed: suma_registro(0x6e, -1); break;
  case 0xec: call(1); break;
  case 0xeb: tile_y_mueve(-1, 0); break;
  case 0xea: comandos = dir(comandos); break;           /* jump */
  case 0xe9: case 0xe8: case 0xe7: case 0xe6: case 0xe5:  /* flip x */
    for (int i = 0; i < 3; i++) ops_x[i] = -ops_x[i];
    ops_x[3] ^= 1;
    break;
  case 0xe4: cambio_coord = 1; call(0); break;          /* call, keeping the tiles */
  default: return 1;                                    /* not a command: the block ends */
  }
  return 0;
}

static void interpreta(void) {
  for (;;) {
    int c = roms[comandos++];
    if (ejecuta(c)) break;
  }
}

/* ------------------------------------------------------------------ a room */
void gen_genera(const uint8_t *d) {
  pos_pila = 0;
  while (*d != 0xff) {
    int tipo = dir(0x156d + (d[0] & 0xfe));             /* the block type: the first byte's 7 high bits */
    const uint8_t *tiles = roms + dir(tipo);
    comandos = tipo + 2;
    tile_x = d[1] & 0x1f;
    tile_y = d[2] & 0x1f;
    datos[12] = d[1] >> 5 & 7;
    datos[13] = d[2] >> 5 & 7;
    datos[15] = datos[16] = 0;
    int altura = 0xff;
    if (d[0] & 1) { altura = d[3]; d++; }             /* 4 bytes: a height, and the block hides characters */
    d += 3;
    datos[14] = altura;
    inicia_bloque(tiles, 1, altura);
  }
}

int gen_dir_pantalla(int num) {
  int d = 0x1c000;
  for (int i = 0; i < num; i++) d += roms[d];
  return d;
}

/* ------------------------------------------------------------------ drawing */
void gen_dibuja_tile(int x, int y, int num) {
  const uint8_t *t = roms + 0x8300 + num * 32;
  int tabla = (num & 0x80) ? 2 : 0;
  for (int j = 0; j < 8; j++, y++)
    for (int i = 0; i < 4; i++, t++)
      for (int k = 0; k < 4; k++) {
        int px = x + i * 4 + k, c = cpc_unpack1(*t, k);
        cpc_mode1(px, y, (cpc_get1(px, y) & mascaras[tabla + 1][c]) | mascaras[tabla][c]);
      }
}

static void tira(int *x, int *y, int dx, int dy, int veces) {
  for (int i = 0; i < veces; i++) {
    for (int k = 0; k < GEN_NIVELES; k++) {
      int t = gen_tiles[*y][*x].tile[k];
      if (t) gen_dibuja_tile(32 + *x * 16, *y * 8, t);   /* tile 0 is empty on the Amstrad */
    }
    *x += dx; *y += dy;
  }
}

void gen_dibuja(int animado) {
  int x = 7, y = 8, abajo = 4, derecha = 1, arriba = 5, izquierda = 2;
  while (abajo < 20) {                                  /* from the centre out, a ring at a time */
    tira(&x, &y, 0, 1, abajo);
    tira(&x, &y, 1, 0, derecha);
    tira(&x, &y, 0, -1, arriba);
    tira(&x, &y, -1, 0, izquierda);
    abajo += 2; derecha += 2; arriba += 2; izquierda += 2;
    if (animado) plat_sleep(100);
  }
}

void gen_limpia(int ink) {
  memset(gen_tiles, 0, sizeof(TileInfo) * 20 * 16);
  for (int j = 0; j < 160; j++) for (int i = 32; i < 32 + 256; i++) cpc_mode1(i, j, ink);
}

void gen_free(void) { free(gen_tiles); gen_tiles = NULL; }

int gen_init(uint8_t *r) {
  roms = r;
  if (!gen_tiles) gen_tiles = calloc(20, sizeof *gen_tiles);
  if (!gen_tiles) return -1;
  ops_x[0] = ops_x[1] = ops_x[2] = 1; ops_x[3] = 0;
  cambio_coord = 0;
  for (int i = 0; i < 4; i++) {
    int b0 = i & 1, b1 = i >> 1 & 1;
    mascaras[0][i] = ((b1 & b0) << 1) | b0;                               /* or:  0 1 0 3 */
    mascaras[1][i] = (((b1 ^ b0) & b1) << 1) | ((b1 ^ b0) & b1);          /* and: 0 0 3 0 */
    mascaras[2][i] = (b1 << 1) | (b1 & b0);                               /* or:  0 0 2 3 */
    mascaras[3][i] = (((b1 ^ b0) & b0) << 1) | ((b1 ^ b0) & b0);          /* and: 0 3 0 0 */
  }
  return 0;
}

int gen_mascara(int tabla, int ink) { return mascaras[tabla][ink & 3]; }
