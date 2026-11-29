/*
 * ABADIA47 - the scoreboard: the day and the hour, the obsequium bar, the objects carried, the phrases scrolling.
 * C translation of VIGASOCO's Abadia driver (Marcador.cpp, GestorFrases.cpp) by Manuel Abadia, (c) 2003-2005 the
 * VIGASOCO Project Team - VIGASOCO's licence (LICENSE), credits in NOTICE. The Amstrad's own drawing (the driver's
 * CPC code), everything from the game's data:
 *   0x1e328  the scoreboard's picture (256x32, mode 1)       0x4fa7  each day's numeral (3 digits a day)
 *   0x4fbc   the hours' names (7 letters each)                0xb400  the font (8x8, from '-')
 *   0xab39 / 0xab49 / 0x5581  the numeral's I, V and blank    the phrases: frases.c (0xbb00, 0xb580, 0x38e2)
 */
#include <string.h>
#include "cpc.h"
#include "plat.h"
#include "frases.h"
#include "motor.h"
#include "entidades.h"
#include "logica.h"
#include "personajes.h"
#include "marcador.h"

extern uint8_t *abadia_roms;
#define roms abadia_roms

static const int duracionEtapasDia[7][7] = {
  { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x05, 0x00, 0x05, 0x00, 0x00 },
  { 0x00, 0x00, 0x05, 0x00, 0x05, 0x00, 0x00 }, { 0x0f, 0x00, 0x00, 0x00, 0x05, 0x00, 0x00 },
  { 0x0f, 0x00, 0x05, 0x00, 0x00, 0x00, 0x00 }, { 0x0f, 0x00, 0x05, 0x00, 0x05, 0x00, 0x00 },
  { 0x0f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },
};

static const uint8_t *nombreMomentoDia;
static int numPosScrollDia;

static void rect(int x, int y, int w, int h, int ink) {
  for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) cpc_mode1(i, j, ink);
}

/* ------------------------------------------------------------------ characters */
void marcador_caracter(int c, int x, int y, int tinta, int fondo) {
  c &= 0x7f;
  if (c != 0x20 && c < 0x2d) return;
  const uint8_t *d = (c == 0x20) ? roms + 0x38e7 : roms + 0xb400 + 8 * (c - 0x2d);
  for (int j = 0; j < 8; j++, d++)
    for (int i = 0; i < 8; i++) cpc_mode1(x + i, y + j, (*d & (0x80 >> i)) ? tinta : fondo);
}

void marcador_imprime(const char *s, int x, int y, int tinta, int fondo) {
  for (int i = 0; s[i]; i++) marcador_caracter((uint8_t)s[i], x + 8 * i, y, tinta, fondo);
}

/* ------------------------------------------------------------------ the day */
static void digito_dia(int digito, int x, int y) {
  int d = (digito == 2) ? 0xab49 : (digito == 1) ? 0xab39 : 0x5581;
  const uint8_t *p = roms + d;
  for (int j = 0; j < 8; j++) {
    for (int i = 0; i < 2; i++, p++) for (int k = 0; k < 4; k++) cpc_mode1(x + 4 * i + k, y + j, cpc_unpack1(*p, k));
    if (digito == 0) p -= 2;
  }
}

static void dibuja_dia(int dia) {
  const uint8_t *d = roms + 0x4fa7 + (dia - 1) * 3;
  for (int i = 0; i < 3; i++) digito_dia(d[i], 68 + 8 * i, 165);
}

/* the hour's name scrolls in again (after loading a game) */
void marcador_reinicia_hora(void) {
  nombreMomentoDia = roms + 0x4fbc + 7 * logica.momentoDia;
  numPosScrollDia = 9;
  marcador_paleta();
}

void marcador_avanza_momento(void) {
  if (++logica.momentoDia > COMPLETAS) {
    logica.momentoDia = 0;
    if (++logica.dia > 7) logica.dia = 1;
    dibuja_dia(logica.dia);
  }
  nombreMomentoDia = roms + 0x4fbc + 7 * logica.momentoDia;
  numPosScrollDia = 9;
  logica.duracionMomentoDia = duracionEtapasDia[logica.dia - 1][logica.momentoDia] * 0x100;
  marcador_paleta();
}

void marcador_paleta(void) {
  int noche = logica.momentoDia == NOCHE || logica.momentoDia == COMPLETAS;
  cpc_set_palette(PAL_GAME[noche ? PAL_NIGHT : PAL_DAY], 4);
}

void marcador_muestra_dia(void) {
  dibuja_dia(logica.dia);
  logica.momentoDia--;
  marcador_avanza_momento();
}

void marcador_scroll_momento(void) {
  if (!numPosScrollDia) return;
  numPosScrollDia--;
  int c = 0x20;
  if (numPosScrollDia < 7) c = *nombreMomentoDia++;
  for (int j = 0; j < 8; j++) for (int i = 0; i < 48; i++) cpc_mode1(44 + i - 8, 180 + j, cpc_get1(44 + i, 180 + j));
  marcador_caracter(c, 84, 180, 0, 3);
}

/* ------------------------------------------------------------------ obsequium, objects */
static void barra(int l, int ink, int x, int y) { if (l) rect(x, y, l, 6, ink); }

void marcador_decrementa_obsequium(int n) {
  logica.obsequium -= n;
  if (logica.obsequium < 0) {
    if (!logica.haFracasado && logica.personajes[3]) logica.personajes[3]->estado = 0x0b;   /* the Abbot throws him out */
    logica.obsequium = 0;
  }
  barra(logica.obsequium, 2, 240, 177);
  barra(31 - logica.obsequium + 1, 0, 240 + logica.obsequium, 177);
}

void marcador_dibuja_objetos(int obj, int mascara) {
  int x = 100, y = 176;
  for (int h = 0; h < 6; h++) {
    if (!mascara) return;
    if (mascara & 0x80) {
      if (obj & 0x80) {
        Sprite *s = objetos[h].e.sprite;
        const uint8_t *p = roms + s->despGfx;
        for (int j = 0; j < s->alto; j++)
          for (int i = 0; i < s->ancho; i++, p++) for (int k = 0; k < 4; k++) cpc_mode1(x + 4 * i + k, y + j, cpc_unpack1(*p, k));
      } else rect(x, y, 16, 12, 0);
    }
    mascara = (mascara << 1) & 0xff;
    obj = (obj << 1) & 0xff;
    x += 20;
    if (h == 2) x += 4;
  }
}

void marcador_dibuja(void) {
  rect(0, 160, 320, 40, 0);
  const uint8_t *p = roms + 0x1e328;
  for (int j = 0; j < 32; j++)
    for (int i = 0; i < 256 / 4; i++, p++) for (int k = 0; k < 4; k++) cpc_mode1(32 + 4 * i + k, 160 + j, cpc_unpack1(*p, k));
  rect(96, 162, 128, 2, 0);
}

void marcador_limpia_frases(void) { rect(96, 164, 128, 8, 0); }

/* ------------------------------------------------------------------ the phrases (GestorFrases) */
static int contadorActualizacion, espaciosParaFin, fraseTerminada = 1, reproduciendo, mostrando;
static char fraseBuf[256];
static const char *frase = fraseBuf;

static void dibuja_frase(int n) {
  fraseTerminada = 0;
  reproduciendo = mostrando = 1;
  frase_decode(roms, n, fraseBuf, sizeof fraseBuf);
  frase = fraseBuf;
  espaciosParaFin = 0;
  plat_sound(SFX_HABLA_ID);
}

void frases_muestra(int n) { if (!mostrando) dibuja_frase(n); }
void frases_muestra_ya(int n) { reproduciendo = mostrando = 0; marcador_limpia_frases(); dibuja_frase(n); }
int  frases_mostrando(void) { return mostrando; }
void frases_actualiza_estado(void) { mostrando = reproduciendo; }

static void scroll_frase(void) {
  for (int j = -2; j < 8; j++) for (int i = 0; i < 120; i++) cpc_mode1(104 + i - 8, 164 + j, cpc_get1(104 + i, 164 + j));
}

void frases_procesa(void) {
  if (++contadorActualizacion != 2) return;
  contadorActualizacion = 0;
  if (!reproduciendo) return;
  if (!fraseTerminada) {
    int c = (uint8_t)*frase;
    if (c) frase++;
    if (!*frase) { fraseTerminada = 1; espaciosParaFin = 17; }
    scroll_frase();
    marcador_caracter(c ? c : 0x20, 216, 164, 3, 0);
  } else if (espaciosParaFin) {
    if (--espaciosParaFin) { scroll_frase(); marcador_caracter(0x20, 216, 164, 3, 0); }
    else reproduciendo = 0;
  }
}

void frases_init(void) { contadorActualizacion = espaciosParaFin = reproduciendo = mostrando = 0; fraseTerminada = 1; }
