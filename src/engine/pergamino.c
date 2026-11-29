/*
 * ABADIA47 - the manuscript: the parchment, its handwriting, the page turns.
 * C translation of VIGASOCO's Abadia driver (Pergamino.cpp) by Manuel Abadia, (c) 2003-2005 the VIGASOCO Project
 * Team - VIGASOCO's licence (LICENSE), credits in NOTICE. The Amstrad's own drawing (its 4 inks), as the driver did
 * before the VGA remake; the parchment's edges and the letters' strokes come from the game's data:
 *   0x680c  the letters: a table of 16-bit offsets (from 0x20), each letter a list of strokes, a byte each
 *           (y << 4 | x from the letter's corner), ended by 0xf? whose low nibble is the letter's width
 *   0x788a  the top edge, 0x7a0a the right, 0x7b8a the left, 0x7d0a the bottom (Amstrad mode 1 bytes)
 */
#include "cpc.h"
#include "plat.h"
#include "pergamino.h"

static const uint8_t *roms;
static int salir;                     /* the player asked to leave */
static int saltar;                    /* ENTER / SPACE: the rest of the text is skipped */

static void espera(int ms) {
  if (salir) return;
  if (plat_sleep(ms)) salir = 1;
  plat_input_update();
  if (plat_held(IN_QUIT)) salir = 1;
  if (plat_held(IN_BUTTON1) || plat_held(IN_SPACE)) saltar = 1;
}

static void rect(int x, int y, int w, int h, int ink) {
  for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) cpc_mode1(i, j, ink);
}

/* a horizontal edge of the parchment: 8 pixels high */
static void tira_horizontal(int y, const uint8_t *data) {
  for (int i = 0; i < 192 / 4; i++)
    for (int j = 0; j < 8; j++, data++)
      for (int k = 0; k < 4; k++) cpc_mode1(64 + 4 * i + k, j + y, cpc_unpack1(*data, k));
}

/* a vertical edge: 8 pixels wide */
static void tira_vertical(int x, const uint8_t *data) {
  for (int j = 0; j < 192; j++)
    for (int i = 0; i < 2; i++, data++)
      for (int k = 0; k < 4; k++) cpc_mode1(x + 4 * i + k, j, cpc_unpack1(*data, k));
}

static void dibuja(void) {
  rect(0, 0, 320, 200, 0);
  rect(0, 0, 64, 200, 1);                 /* around the parchment */
  rect(192 + 64, 0, 64, 200, 1);
  rect(0, 192, 320, 8, 1);
  tira_horizontal(0, roms + 0x788a);
  tira_vertical(248, roms + 0x7a0a);
  tira_vertical(64, roms + 0x7b8a);
  tira_horizontal(184, roms + 0x7d0a);
}

/* ------------------------------------------------------------------ the page turn */
/* a right triangle of color1, its legs on the axes, and the 4 pixels right of its hypotenuse cleared to color2 */
static void triangulo(int x, int y, int lado, int color1, int color2) {
  lado *= 4;
  for (int j = 0; j < lado; j++) {
    for (int i = 0; i <= j; i++) cpc_mode1(x + i, y + j, color1);
    for (int i = 0; i < 4; i++) cpc_mode1(x + j + i + 1, y + j, color2);
  }
}

static void bloque(int x, int y, int w8, int h, const uint8_t *data) {   /* w8: bytes a row (4 pixels each) */
  for (int j = 0; j < h; j++)
    for (int i = 0; i < w8; i++, data++)
      for (int k = 0; k < 4; k++) cpc_mode1(x + 4 * i + k, y + j, cpc_unpack1(*data, k));
}

/* the top edge (8x8) and the right edge (8x8) the corner went over */
static void restaura_superior_derecha(int x, int y, int lado) {
  x += 4;
  const uint8_t *data = roms + 0x788a + (48 - lado) * 4 * 2;
  for (int i = 0; i < 2; i++)                          /* the top edge is stored by columns */
    for (int j = 0; j < 8; j++, data++)
      for (int k = 0; k < 4; k++) cpc_mode1(x + 4 * i + k, y + j, cpc_unpack1(*data, k));
  y = (lado - 3) * 4;
  bloque(248, y, 2, 8, roms + 0x7a0a + y * 2);
}

/* the bottom edge (4x8) */
static void restaura_inferior(int lado) {
  int x = 64 + lado * 4;
  const uint8_t *data = roms + 0x7d0a + lado * 4 * 2;
  for (int j = 0; j < 8; j++, data++)
    for (int k = 0; k < 4; k++) cpc_mode1(x + k, 184 + j, cpc_unpack1(*data, k));
}

static void pasa_pagina(void) {
  int x = 240, y = 0, dim = 3;
  for (int n = 0; n < 45 && !salir; n++) {             /* from the top right corner to the middle */
    triangulo(x, y, dim, 1, 0);
    espera(20);
    restaura_superior_derecha(x, y, dim);
    x -= 4; dim++;
  }
  restaura_superior_derecha(x, y, dim);
  x = 64; y = 4; dim = 47;
  for (int n = 0; n < 46 && !salir; n++) {             /* from the middle to the bottom left corner */
    triangulo(x, y, dim, 1, 0);
    espera(20);
    y -= 4;
    bloque(x, y, 2, 4, roms + 0x7b8a + y * 2);         /* the left edge under it */
    restaura_inferior(dim);
    y += 8; dim--;
  }
  restaura_inferior(1);
  restaura_inferior(0);
}

/* ------------------------------------------------------------------ the text */
static int letra(int c) { return roms[0x680c + 2 * (c - 0x20)] | roms[0x680c + 2 * (c - 0x20) + 1] << 8; }

static void dibuja_texto(const uint8_t *texto) {
  int x = 76, y = 16;
  for (;;) {
    plat_input_update();
    if (plat_held(IN_BUTTON1) || plat_held(IN_SPACE)) saltar = 1;
    if (salir || saltar) break;
    int c = *texto;
    switch (c) {
    case 0x1a:                                          /* the end: stays until a key */
      espera(30);
      break;
    case 0x0d:                                          /* new line */
      x = 76; y += 16;
      espera(600);
      if (y > 164) { x = 76; y = 16; espera(2000); pasa_pagina(); }
      break;
    case 0x20:
      x += 10;
      espera(30);
      break;
    case 0x0a:                                          /* new page */
      x = 76; y = 16;
      espera(3 * 525);
      pasa_pagina();
      break;
    default: {
      if (c < 0x21 || c > 0x7e) break;
      int ink = ((c & 0x60) == 0x40) ? 3 : 2;           /* capitals red, small letters black */
      int off = letra(c);
      if (!off) off = letra('z');
      while ((roms[off] & 0xf0) != 0xf0 && !salir) {
        cpc_mode1(x + (roms[off] & 0x0f), y + (roms[off] >> 4 & 0x0f), ink);
        off++;
        espera(8);                                      /* the pen draws stroke by stroke */
      }
      x += roms[off] & 0x0f;
    } }
    if (c != 0x1a) texto++;
  }
}

int pergamino_muestra(const uint8_t *r, const uint8_t *texto) {
  roms = r;
  salir = saltar = 0;
  cpc_set_palette(PAL_GAME[PAL_BLACK], 4);
  dibuja();
  cpc_set_palette(PAL_GAME[PAL_MANUSCRIPT], 4);
  dibuja_texto(texto);
  return salir;
}
