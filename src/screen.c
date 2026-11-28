/*
 * ABADIA47 - the game's picture on the LCD. See screen.h.
 * (C) 2026 Victor Valdes (valdes.vj@gmail.com) - MIT (LICENSE.MIT). The LCD buffer's layout is learnt as in GB47 and
 * ZX47 (by the same author).
 */
#include <main.h>
#include <dmcp.h>
#include <stdlib.h>
#include <string.h>
#include "cpc.h"
#include "screen.h"

static uint8_t *last;                       /* the ink rows on the LCD (heap, 64 KB) */
static int valid;
static unsigned pal_version = ~0u;
static uint8_t level[16];                   /* each ink's grey: 0 white ... 4 black */
static uint8_t ibit[16][2][2];              /* ink, x parity, y parity -> 1 = black dot */

static uint8_t xbyte[LCD_X], xbit[LCD_X];   /* pixel -> byte and bit mask in lcd_line_addr() */
static int ink_val;                         /* the bit value of a black pixel */
static int learnt;
static int scale = SCALE_ROOM, X0 = 8, Y0 = 0, W = 384, H = 240;
static int SX = 32, SY = 0, SW = 256, SH = 160;   /* the part of the picture shown */
static uint16_t srcx[LCD_X];                /* LCD column (from X0) -> picture column */
static uint8_t srcy[LCD_Y];                 /* LCD line (from Y0) -> picture line */

static void make_maps(void) {
  for (int i = 0; i < W; i++) srcx[i] = (uint16_t)(SX + i * SW / W);
  for (int j = 0; j < H; j++) srcy[j] = (uint8_t)(SY + j * SH / H);
}

void screen_scale(int s) {
  scale = s;
  if (s == SCALE_ONE) { X0 = 40; Y0 = 20; W = CPC_W; H = CPC_H; SX = 0; SY = 0; SW = CPC_W; SH = CPC_H; }
  else if (s == SCALE_FULL) { X0 = 8; Y0 = 0; W = 384; H = 240; SX = 0; SY = 0; SW = CPC_W; SH = CPC_H; }
  else { X0 = 8; Y0 = 0; W = 384; H = 240; SX = 32; SY = 0; SW = 256; SH = 160; }
  make_maps();
  valid = 0;
}

int screen_get_scale(void) { return scale; }

/* ------------------------------------------------------------------ the LCD buffer's layout */
static int find_bit(int x, int y, int *byte, int *bit, int *val) {
  uint8_t a[LCD_LINE_BUF_SIZE], b[LCD_LINE_BUF_SIZE];
  lcd_fill_rect((uint32_t)x, (uint32_t)y, 1, 1, 1);
  memcpy(a, lcd_line_addr(y), sizeof a);
  lcd_fill_rect((uint32_t)x, (uint32_t)y, 1, 1, 0);
  memcpy(b, lcd_line_addr(y), sizeof b);
  for (int i = 0; i < (int)sizeof a; i++) {
    uint8_t d = (uint8_t)(a[i] ^ b[i]);
    if (!d) continue;
    for (int k = 0; k < 8; k++)
      if (d == (1u << k)) { *byte = i; *bit = k; *val = (a[i] >> k) & 1; return 1; }
    return 0;
  }
  return 0;
}

static int learn(void) {
  int byte, bit, val;
  for (int x = 0; x < LCD_X; x++) {
    if (!find_bit(x, 30, &byte, &bit, &val)) return 0;
    xbyte[x] = (uint8_t)byte; xbit[x] = (uint8_t)(1u << bit);
    if (x == 0) ink_val = val; else if (val != ink_val) return 0;
  }
  return 1;
}

/* ------------------------------------------------------------------ inks to greys */
/* the greys from the inks' brightness (0-4, dark = 4); with 4 inks or fewer, each ink gets its own grey */
static void make_greys(void) {
  int n = 16, used = 0;
  for (int i = 0; i < 16; i++) level[i] = (uint8_t)(4 - (cpc_luma(cpc_palette[i]) * 4 + 127) / 255);
  /* the inks the picture uses: a game palette has 4 */
  uint8_t seen[16] = {0};
  for (int i = 0; i < CPC_W * CPC_H; i += 7) seen[cpc_ink[i] & 15] = 1;
  for (int i = 0; i < 16; i++) used += seen[i];
  if (used <= 4) {
    n = 4;
    int order[4] = { 0, 1, 2, 3 };              /* inks 0-3 from light to dark */
    for (int a = 0; a < 4; a++)
      for (int b = a + 1; b < 4; b++)
        if (cpc_luma(cpc_palette[order[b]]) > cpc_luma(cpc_palette[order[a]])) { int t = order[a]; order[a] = order[b]; order[b] = t; }
    /* the lightest white, the darkest black, the two between them two greys in their order (dots 1-3) */
    int l1 = level[order[1]], l2 = level[order[2]];
    if (l1 < 1) l1 = 1;
    if (l1 > 2) l1 = 2;
    if (l2 <= l1) l2 = l1 + 1;
    if (l2 > 3) l2 = 3;
    int same01 = cpc_palette[order[0]] == cpc_palette[order[1]];
    level[order[0]] = 0;
    level[order[1]] = (uint8_t)(same01 ? 0 : l1);
    level[order[2]] = (uint8_t)l2;
    level[order[3]] = 4;
    for (int k = 1; k < 4; k++)                  /* the same colour twice: the same grey */
      for (int m = 0; m < k; m++) if (cpc_palette[order[k]] == cpc_palette[order[m]]) level[order[k]] = level[order[m]];
  }
  (void)n;
  static const uint8_t bayer[2][2] = { { 0, 2 }, { 3, 1 } };   /* a dot is black when the grey is above it */
  for (int i = 0; i < 16; i++)
    for (int xo = 0; xo < 2; xo++)
      for (int yo = 0; yo < 2; yo++) ibit[i][xo][yo] = level[i] > bayer[yo][xo];
  pal_version = cpc_palette_version;
}

void screen_greys(int *levels, int n) { for (int i = 0; i < n && i < 16; i++) levels[i] = level[i]; }

/* ------------------------------------------------------------------ setup */
int screen_init(void) {
  if (!last) last = malloc(CPC_W * CPC_H);
  if (!last) return -1;
  if (!learnt) learnt = learn();
  make_maps();
  valid = 0;
  return 0;
}

void screen_free(void) { free(last); last = NULL; }
void screen_invalidate(void) { valid = 0; }

/* ------------------------------------------------------------------ a frame */
static void put_line(int y) {                   /* LCD line Y0 + y from its picture line */
  const uint8_t *row = cpc_ink + srcy[y] * CPC_W;
  int ly = Y0 + y, yo = ly & 1;
  uint8_t *p = lcd_line_addr(ly);
  for (int i = 0; i < W; i++) {
    int x = X0 + i;
    if (ibit[row[srcx[i]] & 15][x & 1][yo] == ink_val) p[xbyte[x]] |= xbit[x]; else p[xbyte[x]] &= (uint8_t)~xbit[x];
  }
}

int screen_render(void) {
  if (!last || !cpc_ink) return 0;
  if (cpc_palette_version != pal_version || !valid) { make_greys(); valid = 0; }
  lcd_refresh_wait();
  static uint8_t changed[CPC_H];
  for (int r = 0; r < CPC_H; r++) {
    changed[r] = !valid || memcmp(cpc_ink + r * CPC_W, last + r * CPC_W, CPC_W);
    if (changed[r]) memcpy(last + r * CPC_W, cpc_ink + r * CPC_W, CPC_W);
  }
  int first = -1, lines = 0;
  for (int y = 0; y <= H; y++) {
    int ch = y < H && changed[srcy[y]];
    if (ch) { put_line(y); if (first < 0) first = y; }
    else if (first >= 0) {                       /* send the band of changed lines */
      if (lines) lcd_refresh_wait();
      lcd_refresh_lines(Y0 + first, y - first);
      lines += y - first;
      first = -1;
    }
  }
  valid = 1;
  return lines;
}
