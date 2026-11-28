/*
 * ABADIA47 - the game's picture: 320x200 pixels of ink numbers, and its palette. See cpc.h.
 * (C) 2026 Victor Valdes (valdes.vj@gmail.com) - MIT (LICENSE.MIT)
 */
#include <stdlib.h>
#include <string.h>
#include "cpc.h"

uint8_t *cpc_ink;
uint8_t cpc_palette[16];
unsigned cpc_palette_version;

/* the palettes, as VIGASOCO's Paleta (Amstrad hardware colour numbers) */
const uint8_t PAL_INTRO[16] = { 7, 20, 11, 3, 6, 12, 4, 21, 13, 5, 14, 29, 0, 28, 31, 27 };
const uint8_t PAL_GAME[4][4] = {
  { 20, 20, 20, 20 },        /* black */
  {  7, 28, 20, 12 },        /* the manuscript */
  {  6, 14,  3, 20 },        /* day */
  {  4, 29,  0, 20 },        /* night */
};

/* the Amstrad's 32 hardware colours: each of R, G, B is 0, half or full (0, 1, 2) */
static const uint8_t HW_RGB[32] = {          /* R*9 + G*3 + B */
  13, 13, 7, 25, 1, 19, 4, 22, 19, 25, 24, 26, 18, 20, 21, 23,
  1, 7, 6, 8, 0, 2, 3, 5, 10, 16, 16, 17, 9, 11, 12, 14,
};

int cpc_luma(int hw) {
  int v = HW_RGB[hw & 31], r = v / 9, g = v / 3 % 3, b = v % 3;
  return (r * 77 + g * 150 + b * 29) * 255 / (2 * 256);
}

int cpc_init(void) {
  if (!cpc_ink) cpc_ink = malloc(CPC_W * CPC_H);
  if (!cpc_ink) return -1;
  memset(cpc_ink, 0, CPC_W * CPC_H);
  return 0;
}

void cpc_free(void) { free(cpc_ink); cpc_ink = NULL; }

void cpc_set_palette(const uint8_t *hw, int n) {
  for (int i = 0; i < n && i < 16; i++) cpc_palette[i] = hw[i];
  cpc_palette_version++;
}

/* mode 0: 2 pixels a byte, pixel 0 in bits 7 3 5 1 (ink bits 0 1 2 3), pixel 1 in bits 6 2 4 0 */
int cpc_unpack0(uint8_t b, int n) {
  b = (uint8_t)(b << n);
  return (b >> 7 & 1) | (b >> 2 & 2) | (b >> 3 & 4) | (b << 2 & 8);
}

/* mode 1: 4 pixels a byte, pixel n in bits 7-n (ink bit 0) and 3-n (ink bit 1) */
int cpc_unpack1(uint8_t b, int n) { return (b >> (7 - n) & 1) | (b >> (3 - n) << 1 & 2); }

static const uint8_t *line(const uint8_t *scr, int y) { return scr + (y & 7) * 0x800 + (y >> 3) * 80; }

void cpc_show_mode0(const uint8_t *scr) {
  for (int y = 0; y < CPC_H; y++) {
    const uint8_t *l = line(scr, y);
    for (int i = 0; i < 80; i++) { cpc_mode0(2 * i, y, cpc_unpack0(l[i], 0)); cpc_mode0(2 * i + 1, y, cpc_unpack0(l[i], 1)); }
  }
}

void cpc_show_mode1(const uint8_t *scr) {
  for (int y = 0; y < CPC_H; y++) {
    const uint8_t *l = line(scr, y);
    for (int i = 0; i < 80; i++) for (int n = 0; n < 4; n++) cpc_mode1(4 * i + n, y, cpc_unpack1(l[i], n));
  }
}
