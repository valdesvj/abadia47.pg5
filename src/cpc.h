/*
 * ABADIA47 - the game's picture: 320x200 pixels of ink numbers, and its palette. (C) 2026 Victor Valdes - MIT
 *
 * This is not an Amstrad emulator: it's the picture buffer the C engine draws into (as VIGASOCO's CPC6128 class),
 * plus the few lines that unpack the game's data, which is stored as Amstrad screen bytes and Amstrad colour
 * numbers. Mode 1 pixels (the game) are one buffer pixel; mode 0 pixels (the title picture) two.
 */
#ifndef ABADIA_CPC_H
#define ABADIA_CPC_H
#include <stdint.h>

#define CPC_W 320
#define CPC_H 200

extern uint8_t *cpc_ink;                   /* CPC_W x CPC_H ink numbers (heap) */
extern uint8_t cpc_palette[16];            /* each ink's Amstrad hardware colour (0-31) */
extern unsigned cpc_palette_version;       /* changes with the palette: the screen redoes its greys */

int  cpc_init(void);                       /* 0 ok, -1 no memory */
void cpc_free(void);
void cpc_set_palette(const uint8_t *hw, int n);
int  cpc_luma(int hw);                     /* a hardware colour's brightness, 0-255 */

static inline void cpc_mode1(int x, int y, int ink) { cpc_ink[y * CPC_W + x] = (uint8_t)ink; }
static inline void cpc_mode0(int x, int y, int ink) { uint8_t *p = cpc_ink + y * CPC_W + 2 * x; p[0] = p[1] = (uint8_t)ink; }
static inline int  cpc_get1(int x, int y) { return cpc_ink[y * CPC_W + x]; }

/* the game's data in the Amstrad's screen layout (16 KB: line y at (y & 7) * 0x800 + (y >> 3) * 80) */
void cpc_show_mode0(const uint8_t *scr);
void cpc_show_mode1(const uint8_t *scr);
/* one byte of Amstrad pixels: 2 in mode 0, 4 in mode 1 */
int  cpc_unpack0(uint8_t b, int n);
int  cpc_unpack1(uint8_t b, int n);

/* the palettes the engine uses (VIGASOCO's Paleta): the title picture's 16 inks, and the game's 4-ink ones */
extern const uint8_t PAL_INTRO[16];
enum { PAL_BLACK, PAL_MANUSCRIPT, PAL_DAY, PAL_NIGHT };
extern const uint8_t PAL_GAME[4][4];

#endif
