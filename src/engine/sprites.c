/*
 * ABADIA47 - the sprites, mixed with the room's tiles by depth.
 * C translation of VIGASOCO's Abadia driver (Sprite.cpp, SpriteMonje.cpp, SpriteLuz.cpp, MezcladorSprites.cpp) by
 * Manuel Abadia, (c) 2003-2005 the
 * VIGASOCO Project Team - VIGASOCO's licence (LICENSE), credits in NOTICE. The Amstrad's own drawing (the driver's
 * original code, before the VGA remake): sprites are Amstrad mode 1 bytes in the game's memory, ink 0 transparent.
 *
 * Each changed sprite gets a piece of the mixing buffer the size of the tiles it covers (and the place it left);
 * the tiles and every sprite there are drawn into it from the back to the front, each tile once, between the
 * depths of the sprites in front and behind; then the piece goes to the picture.
 */
#include <stdlib.h>
#include <string.h>
#include "cpc.h"
#include "generador.h"
#include "motor.h"

#define BUFFER_MEZCLAS 8192          /* as VIGASOCO */

static uint8_t *buf;
static int sgte_pos;
static int lista[MAX_SPRITES];
static int bufTilesPosX, bufTilesPosY;
extern uint8_t *abadia_roms;         /* engine/juego.c */
int gen_mascara(int tabla, int ink);  /* generador.c */

uint8_t *sprites_buffer(void) { return buf; }       /* the path finder's stack too (buscador.c) */

int sprites_init(void) {
  if (!buf) buf = malloc(BUFFER_MEZCLAS);
  return buf ? 0 : -1;
}

void sprites_free(void) { free(buf); buf = NULL; }

/* ------------------------------------------------------------------ one sprite */
void sprite_prepara_cambio(Sprite *s) {
  s->oldPosXPant = s->posXPant; s->oldPosYPant = s->posYPant;
  s->oldAncho = s->ancho; s->oldAlto = s->alto;
}

/* the area widened to the tiles the sprite covers (x in 4-pixel units, y in 8-pixel tiles) */
static void ajusta_a_tiles(Sprite *s) {
  s->posXTile = s->posXPant & 0xfc;
  s->posYTile = s->posYPant & 0xf8;
  s->anchoFinal = (s->ancho + (s->posXPant & 3) + 3) & 0xfc;
  s->altoFinal = (s->alto + (s->posYPant & 7) + 7) & 0xf8;
}

/* ... and to the place it left */
static void amplia_dim_viejo(Sprite *s) {
  int dx = s->posXTile - s->oldPosXPant;
  if (dx >= 0) {
    int cubierto = dx + s->anchoFinal, viejo = s->oldAncho;
    if (cubierto >= viejo) viejo = cubierto;
    s->posXTile = s->oldPosXPant & 0xfc;
    s->anchoFinal = (viejo + (s->oldPosXPant & 3) + 3) & 0xfc;
  } else {
    int cubierto = -dx + s->oldAncho;
    if (s->anchoFinal < cubierto) s->anchoFinal = (cubierto + 3) & 0xfc;
  }
  int dy = s->posYTile - s->oldPosYPant;
  if (dy >= 0) {
    int cubierto = dy + s->altoFinal, viejo = s->oldAlto;
    if (cubierto >= viejo) viejo = cubierto;
    s->posYTile = s->oldPosYPant & 0xf8;
    s->altoFinal = (viejo + (s->oldPosYPant & 7) + 7) & 0xf8;
  } else {
    int cubierto = -dy + s->oldAlto;
    if (s->altoFinal < cubierto) s->altoFinal = (cubierto + 7) & 0xf8;
  }
}

/* the monks' habits by animation (orientation on screen << 2 | step); the mirrored ones at +0xc000 */
static const int despAnimTraje[16] = {
  0x0ab59 + 0x0082, 0x0ab59 + 0x0000, 0x0ab59 + 0x0082, 0x0ab59 + 0x00fa,
  0x0ab59 + 0x0262, 0x0ab59 + 0x0172, 0x0ab59 + 0x0262, 0x0ab59 + 0x01ef,
  0x16b59 + 0x0262, 0x16b59 + 0x0172, 0x16b59 + 0x0262, 0x16b59 + 0x01ef,
  0x16b59 + 0x0082, 0x16b59 + 0x0000, 0x16b59 + 0x0082, 0x16b59 + 0x00fa,
};

/* the lamp's light (SpriteLuz): 80x80 pixels around Adso, black but for a round patch of 4x4 blocks */
static const uint16_t rellenoLuz[16] = {
  0x00e0, 0x03f8, 0x07fc, 0x07fc, 0x0ffe, 0x0ffe, 0x1fff, 0x1fff,
  0x1fff, 0x1fff, 0x0ffe, 0x0ffe, 0x07fc, 0x07fc, 0x03f8, 0x00e0,
};
static int luzFlipX, rellenoArriba, rellenoAbajo, rellenoIzquierda, rellenoDerecha;

void sprite_luz_ajusta(Sprite *luz, const Sprite *pers, int flipX) {
  luz->posXLocal = luz->posYLocal = 0xfe;             /* in front of everything */
  rellenoIzquierda = (pers->posXPant & 3) * 4;
  rellenoDerecha = (4 - (pers->posXPant & 3)) * 4;
  rellenoArriba = ((pers->posYPant & 7) >= 4) ? 0xf0 * 4 : 0xa0 * 4;
  rellenoAbajo = ((pers->posYPant & 7) >= 4) ? 0xa0 * 4 : 0xf0 * 4;
  luz->posXPant = (pers->posXPant & 0xfc) - 8;
  if (luz->posXPant < 0) luz->posXPant = 0;
  luz->posYPant = (pers->posYPant & 0xf8) - 24;
  if (luz->posYPant < 0) luz->posYPant = 0;
  luz->oldPosXPant = luz->posXPant; luz->oldPosYPant = luz->posYPant;
  luzFlipX = flipX;
}

void sprite_luz_init(Sprite *luz) {
  luz->tipo = SPR_LUZ;
  luz->ancho = luz->oldAncho = 80 / 4;
  luz->alto = luz->oldAlto = 80;
  luz->posXLocal = luz->posYLocal = 0xfe;
}

static void dibuja_luz(Sprite *spr) {
  uint8_t *b = buf + spr->despBuffer, *fin = buf + BUFFER_MEZCLAS;
#define NEGRO(p) do { for (int l_ = 0; l_ < 4; l_++) if ((p) + 80 * l_ < fin) (p)[80 * l_] = 3; } while (0)
  for (int i = 0; i < rellenoArriba && b < fin; i++) *b++ = 3;
  for (int j = 0; j < 15; j++) {
    uint8_t *ini = b;
    int patron = rellenoLuz[j];
    for (int i = 0; i < rellenoIzquierda; i++, b++) NEGRO(b);
    if (luzFlipX) patron <<= 1;
    for (int i = 0; i < 16; i++, patron <<= 1) {
      if (!(patron & 0x8000)) for (int k = 0; k < 4; k++, b++) NEGRO(b);
      else b += 4;
    }
    for (int i = 0; i < rellenoDerecha; i++, b++) NEGRO(b);
    b = ini + 80 * 4;
  }
  for (int i = 0; i < rellenoAbajo && b < fin; i++) *b++ = 3;
#undef NEGRO
}

/* the visible part of sprite s into the area of spr (a monk: his face's 10 lines, then the habit) */
static void dibuja(Sprite *s, Sprite *spr, int lx, int ly, int d1x, int d2x, int d1y, int d2y) {
  if (s->tipo == SPR_LUZ) { dibuja_luz(spr); return; }
  int monje = s->tipo == SPR_MONJE, traje = despAnimTraje[s->animacionTraje & 15];
  int src = (monje && d2y >= 10) ? traje + (d2y - 10) * s->ancho + d2x : s->despGfx + d2y * s->ancho + d2x;
  int dst = spr->despBuffer + (d1y * spr->anchoFinal + d1x) * 4;
  for (int y = 0; y < ly; y++, dst += spr->anchoFinal * 4) {
    const uint8_t *p = abadia_roms + src;
    uint8_t *q = buf + dst;
    for (int x = 0; x < lx; x++, p++)
      for (int k = 0; k < 4; k++, q++) { int c = cpc_unpack1(*p, k); if (c) *q = (uint8_t)c; }
    src += s->ancho;
    if (monje && ++d2y == 10) src = traje + d2x;
  }
}

/* ------------------------------------------------------------------ the mixer */
static int recorta(int posVis, int lVis, int pos, int l, int *lClip, int *d1, int *d2) {
  int dif = posVis - pos;
  if (dif == 0) { *d1 = *d2 = 0; *lClip = lVis > l ? l : lVis; }
  else if (dif > 0) {
    if (dif >= l) return 0;
    *d1 = 0; *d2 = dif;
    *lClip = (dif + lVis >= l) ? l - dif : lVis;
  } else {
    dif = -dif;
    if (dif >= lVis) return 0;
    *d1 = dif; *d2 = 0;
    *lClip = (lVis - dif <= l) ? lVis - dif : l;
  }
  return 1;
}

static void combina_tile(Sprite *spr, int tile, int desp) {
  const uint8_t *t = abadia_roms + 0x8300 + tile * 32;
  uint8_t *q = buf + desp;
  int sgte = spr->anchoFinal * 4 - 16;
  if (tile < 0x0b) {                                   /* no transparency */
    for (int j = 0; j < 8; j++, q += sgte)
      for (int i = 0; i < 4; i++, t++) for (int k = 0; k < 4; k++) *q++ = (uint8_t)cpc_unpack1(*t, k);
  } else {
    int tabla = (tile & 0x80) ? 2 : 0;
    for (int j = 0; j < 8; j++, q += sgte)
      for (int i = 0; i < 4; i++, t++)
        for (int k = 0; k < 4; k++, q++) {
          int c = cpc_unpack1(*t, k);
          *q = (uint8_t)((*q & gen_mascara(tabla + 1, c)) | gen_mascara(tabla, c));
        }
  }
}

/* the tiles not drawn yet that are between the depths, into the sprite's area */
static void tiles_entre(Sprite *spr, int pminX, int pminY, int pmaxX, int pmaxY, int desp, int ultima) {
  int nx = spr->anchoFinal / 4, ny = spr->altoFinal / 8;
  for (int j = 0; j < ny; j++, desp += spr->anchoFinal * 4 * 8) {
    int dx = desp;
    for (int i = 0; i < nx; i++, dx += 16) {
      int bx = bufTilesPosX + i, by = bufTilesPosY + j;
      if (bx < 0 || bx >= 16 || by < 0 || by >= 20) continue;
      TileInfo *ti = &gen_tiles[by][bx];
      int pintado = 0;
      for (int k = 0; k < GEN_NIVELES; k++) {
        if (ti->tile[k] != 0) {                       /* tile 0 is empty on the Amstrad */
          int visible = 1;
          if (!(pintado && (ti->profX[k] & 0x80))) {
            if (ti->profX[k] < pminX && ti->profY[k] < pminY) visible = 0;
            if (visible && (ti->profY[k] >= pmaxY || ti->profX[k] >= pmaxX)) visible = 0;
          } else combina_tile(spr, ti->tile[k], dx);
          if (visible && !(ti->profX[k] & 0x80)) {
            ti->profX[k] |= 0x80;                     /* drawn */
            pintado = 1;
            combina_tile(spr, ti->tile[k], dx);
          }
        }
        if (ultima) ti->profX[k] &= 0x7f;
      }
    }
  }
}

static void vuelca(Sprite *s) {
  int x = s->posXTile, y = s->posYTile, ancho = s->anchoFinal, alto = s->altoFinal, desp = s->despBuffer, salto = 0;
  if (y >= 200) return;
  int dy = y - 40;
  if (dy < 0) { dy = -dy; if (dy >= alto) return; alto -= dy; y = 0; desp += s->anchoFinal * dy * 4; }
  else y = dy;
  if (x >= (32 + 256) / 4) return;
  int dx = x - 32 / 4;
  if (dx < 0) { dx = -dx; if (dx >= ancho) return; ancho -= dx; x = 0; desp += dx * 4; salto += dx * 4; }
  else x = dx;
  if (x + ancho >= 256 / 4) { dx = x + ancho - 256 / 4; ancho -= dx; salto += dx * 4; }
  if (y + alto >= 160) alto -= y + alto - 160;
  x = x * 4 + 32;
  const uint8_t *p = buf + desp;
  for (int j = 0; j < alto; j++, p += salto)
    for (int i = 0; i < ancho * 4; i++) cpc_mode1(x + i, y + j, *p++);
}

static void post_procesa(Sprite **sp, int num);

void sprites_mezcla(Sprite **sp, int num) {
  int n = 0, redib = 0;
  sgte_pos = 0;
  for (int i = num - 1; i >= 0; i--)
    if (sp[i]->esVisible) { lista[n++] = i; if (sp[i]->haCambiado) redib++; }
  if (!redib) return;
  int i = 1, cambio;                                    /* sorted by depth (bubble sort, as the game) */
  do {
    cambio = 0;
    for (int j = n - 1; j >= i; j--)
      if (sp[lista[j - 1]]->profundidad > sp[lista[j]]->profundidad) {
        int t = lista[j - 1]; lista[j - 1] = lista[j]; lista[j] = t; cambio = 1;
      }
    i++;
  } while (cambio || i < n);
  for (int a = 0; a < n; a++) {
    Sprite *spr = sp[lista[a]];
    spr->seHaProcesado = 0;
    if (!spr->haCambiado) continue;
    ajusta_a_tiles(spr);
    amplia_dim_viejo(spr);
    bufTilesPosX = 4 * spr->posXTile / 16 - 32 / 16;
    bufTilesPosY = spr->posYTile / 8 - 40 / 8;
    spr->despBuffer = sgte_pos;
    sgte_pos += spr->anchoFinal * spr->altoFinal * 4;
    if (sgte_pos > BUFFER_MEZCLAS) {                     /* full: draw what's done and go on */
      if (spr->despBuffer == 0) { spr->haCambiado = 0; continue; }   /* too big for the buffer: skip it */
      post_procesa(sp, num);
      return;
    }
    spr->seHaProcesado = 1;
    memset(buf + spr->despBuffer, 0, (size_t)(spr->anchoFinal * spr->altoFinal * 4));
    int pminX = 0, pminY = 0;
    for (int b = 0; b < n; b++) {
      Sprite *m = sp[lista[b]];
      if (m->desaparece) continue;
      int lx, ly, d1x, d2x, d1y, d2y;
      if (!recorta(spr->posXTile, spr->anchoFinal, m->posXPant, m->ancho, &lx, &d1x, &d2x)) continue;
      if (!recorta(spr->posYTile, spr->altoFinal, m->posYPant, m->alto, &ly, &d1y, &d2y)) continue;
      tiles_entre(spr, pminX, pminY, m->posXLocal + 1, m->posYLocal + 1, spr->despBuffer, 0);
      pminX = m->posXLocal + 1; pminY = m->posYLocal + 1;
      dibuja(m, spr, lx, ly, d1x, d2x, d1y, d2y);
    }
    tiles_entre(spr, pminX, pminY, 0xfd, 0xfd, spr->despBuffer, 1);
  }
  post_procesa(sp, num);
}

static void post_procesa(Sprite **sp, int num) {
  for (int i = 0; i < num; i++) {
    Sprite *s = sp[i];
    if (!s->esVisible || !s->seHaProcesado) continue;
    vuelca(s);
    s->haCambiado = 0; s->seHaProcesado = 0;
    if (s->desaparece) { s->desaparece = 0; s->esVisible = 0; }
  }
  int quedan = 0;
  for (int i = 0; i < num; i++) if (sp[i]->esVisible && sp[i]->haCambiado) quedan = 1;
  if (quedan) sprites_mezcla(sp, num);
}
