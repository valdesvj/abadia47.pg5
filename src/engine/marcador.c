/*
 * ABADIA47 - the scoreboard and the phrases. See marcador.h.
 * C translation of VIGASOCO's Abadia driver (Marcador.cpp, GestorFrases.cpp) by Manuel Abadia, (c) 2003-2005 the
 * VIGASOCO Project Team - VIGASOCO's licence (LICENSE), credits in NOTICE. The Amstrad's own drawing (the driver's
 * CPC code): the scoreboard at 0x1e328, the Roman digits of the day, the hours' names at 0x4fbc, the font at 0xb400.
 */
#include <string.h>
#include "cpc.h"
#include "frases.h"
#include "entidades.h"
#include "logica.h"
#include "marcador.h"

extern uint8_t *abadia_roms;                         /* juego.c */
#define roms abadia_roms

/* each day's hours that end by themselves (x 0x100 frames) */
static const uint8_t duracionEtapasDia[7][7] = {
  { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },
  { 0x00, 0x00, 0x05, 0x00, 0x05, 0x00, 0x00 },
  { 0x00, 0x00, 0x05, 0x00, 0x05, 0x00, 0x00 },
  { 0x0f, 0x00, 0x00, 0x00, 0x05, 0x00, 0x00 },
  { 0x0f, 0x00, 0x05, 0x00, 0x00, 0x00, 0x00 },
  { 0x0f, 0x00, 0x05, 0x00, 0x05, 0x00, 0x00 },
  { 0x0f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },
};

static int numPosScrollDia;
static const uint8_t *nombreMomentoDia;

void marcador_rect(int x, int y, int w, int h, int ink) {
  for (int j = y; j < y + h && j < CPC_H; j++) for (int i = x; i < x + w && i < CPC_W; i++) cpc_mode1(i, j, ink);
}

/* ------------------------------------------------------------------ the day and its hours */
static void dibuja_digito_dia(int digito, int x, int y) {
  int desp = digito == 2 ? 0xab49 : digito == 1 ? 0xab39 : 0x5581;   /* I, V, or 8 black pixels */
  const uint8_t *d = roms + desp;
  for (int j = 0; j < 8; j++) {
    for (int i = 0; i < 2; i++, d++) for (int k = 0; k < 4; k++) cpc_mode1(x + 4 * i + k, y + j, cpc_unpack1(*d, k));
    if (digito == 0) d -= 2;
  }
}

static void dibuja_dia(int dia) {
  const uint8_t *d = roms + 0x4fa7 + (dia - 1) * 3;
  for (int i = 0; i < 3; i++) dibuja_digito_dia(d[i], 68 + 8 * i, 165);
}

void marcador_muestra_dia_y_momento(void) {
  int noche = logica.momentoDia == NOCHE || logica.momentoDia == COMPLETAS;
  cpc_set_palette(PAL_GAME[noche ? PAL_NIGHT : PAL_DAY], 4);
  dibuja_dia(logica.dia);
  logica.momentoDia--;                               /* the hour's name scrolls in again */
  marcador_avanza_momento_dia();
}

void marcador_avanza_momento_dia(void) {
  if (++logica.momentoDia > COMPLETAS) {
    logica.momentoDia = NOCHE;
    if (++logica.dia > 7) logica.dia = 1;
    dibuja_dia(logica.dia);
  }
  nombreMomentoDia = roms + 0x4fbc + 7 * logica.momentoDia;
  numPosScrollDia = 9;
  logica.duracionMomentoDia = duracionEtapasDia[logica.dia - 1][logica.momentoDia] * 0x100;
}

void marcador_scroll_momento_dia(void) {
  if (!numPosScrollDia) return;
  numPosScrollDia--;
  int c = 0x20;
  if (numPosScrollDia < 7) c = *nombreMomentoDia++;
  for (int j = 0; j < 8; j++) for (int i = 0; i < 48; i++) cpc_mode1(44 + i - 8, 180 + j, cpc_get1(44 + i, 180 + j));
  marcador_imprime_caracter(c, 84, 180, 3, 2);
}

/* ------------------------------------------------------------------ the obsequium */
void marcador_decrementa_obsequium(int n) {
  logica.obsequium -= n;
  if (logica.obsequium < 0) {
    if (!logica.haFracasado) personajes[ABAD]->estado = 0x0b;   /* the abbot throws Guillermo out */
    logica.obsequium = 0;
  }
  if (logica.obsequium) marcador_rect(240, 177, logica.obsequium, 6, 2);
  marcador_rect(240 + logica.obsequium, 177, 31 - logica.obsequium + 1, 6, 3);
}

/* ------------------------------------------------------------------ the scoreboard */
void marcador_limpia_area(void) { marcador_rect(0, 160, 320, 40, 3); }
void marcador_limpia_area_frases(void) { marcador_rect(96, 164, 128, 8, 3); }

void marcador_dibuja(void) {
  const uint8_t *d = roms + 0x1e328;
  for (int j = 0; j < 32; j++)
    for (int i = 0; i < 64; i++, d++) for (int k = 0; k < 4; k++) cpc_mode1(32 + 4 * i + k, 160 + j, cpc_unpack1(*d, k));
}

void marcador_dibuja_objetos(int obj, int mascara) {
  int x = 100, y = 176;
  for (int h = 0; h < 6; h++) {
    if (!mascara) return;
    if (mascara & (1 << (NUM_OBJETOS - 1))) {
      if (obj & (1 << (NUM_OBJETOS - 1))) {
        Sprite *s = objetos[h].e.sprite;
        const uint8_t *d = roms + s->despGfx;
        for (int j = 0; j < s->alto; j++)
          for (int i = 0; i < s->ancho; i++, d++) for (int k = 0; k < 4; k++) cpc_mode1(x + 4 * i + k, y + j, cpc_unpack1(*d, k));
      } else marcador_rect(x, y, 16, 12, 0);
    }
    mascara <<= 1; obj <<= 1;
    x += 20;
    if (h == 2) x += 4;
  }
}

/* ------------------------------------------------------------------ the game's font */
void marcador_imprime_caracter(int c, int x, int y, int ct, int cf) {
  c &= 0x7f;
  if (c != 0x20 && c < 0x2d) return;
  const uint8_t *d = (c == 0x20) ? roms + 0x38e7 : roms + 0xb400 + 8 * (c - 0x2d);
  for (int j = 0; j < 8; j++, d++)
    for (int i = 0; i < 8; i++) cpc_mode1(x + i, y + j, (*d & (0x80 >> i)) ? ct : cf);
}

void marcador_imprime(const char *s, int x, int y, int ct, int cf) {
  for (int i = 0; s[i]; i++) marcador_imprime_caracter((uint8_t)s[i], x + 8 * i, y, ct, cf);
}

/* ------------------------------------------------------------------ the phrases (GestorFrases) */
int mostrandoFrase;
static int reproduciendoFrase, fraseTerminada, espaciosParaFin, contadorActualizacion;
static char frase[400];
static int posFrase;

void frases_inicia(void) {
  contadorActualizacion = 0;
  reproduciendoFrase = mostrandoFrase = 0;
  fraseTerminada = 0; espaciosParaFin = 0;
}

static void dibuja_frase(int n) {
  fraseTerminada = 0;
  reproduciendoFrase = mostrandoFrase = 1;
  if (frase_decode(roms, n, frase, sizeof frase) == 0) strcpy(frase, " ");
  posFrase = 0;
  espaciosParaFin = 0;
}

void frases_muestra(int n) { if (!mostrandoFrase) dibuja_frase(n); }

void frases_muestra_ya(int n) {
  reproduciendoFrase = mostrandoFrase = 0;
  marcador_limpia_area_frases();
  dibuja_frase(n);
}

void frases_actualiza_estado(void) { mostrandoFrase = reproduciendoFrase; }

static void scroll_frase(void) {
  for (int j = 0; j < 8; j++) for (int i = 0; i < 120; i++) cpc_mode1(104 + i - 8, 164 + j, cpc_get1(104 + i, 164 + j));
}

void frases_procesa(void) {
  if (++contadorActualizacion != 45) return;          /* a letter every 45 interrupts */
  contadorActualizacion = 0;
  if (!reproduciendoFrase) return;
  if (!fraseTerminada) {
    int c = (uint8_t)frase[posFrase++];
    if (!frase[posFrase]) { fraseTerminada = 1; espaciosParaFin = 17; }
    scroll_frase();
    marcador_imprime_caracter(c, 216, 164, 2, 3);
  } else if (espaciosParaFin) {
    if (--espaciosParaFin) { scroll_frase(); marcador_imprime_caracter(0x20, 216, 164, 2, 3); }
    else reproduciendoFrase = 0;
  }
}
