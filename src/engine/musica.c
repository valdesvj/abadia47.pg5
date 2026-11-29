/*
 * ABADIA47 - the game's music and sound effects player. See musica.h.
 * C translation of the Amstrad code (0x0f96-0x1378) from Manuel Abadia's disassembly - VIGASOCO's licence (LICENSE),
 * credits in NOTICE. The note data are the game's, read from the player's files; the comments give the addresses.
 *
 * A channel reads its data: commands (0xf9 jump, 0xfe/0xfd start channel 2/3, 0xfb a tone table, 0xfa a volume /
 * envelope table, 0xfc nothing), then a note: byte 1 octave << 4 | note (0x?f a rest; bit 7 adds noise and a
 * noise period byte), byte 2 its length in tempo units; 0xff ends the channel. Two tables shape the note while it
 * sounds: the tone table (count, pitch step, speed: vibrato and slides) and the volume table (count, volume step,
 * speed; or bit 7: the chip's hardware envelope), 0x7f stop, 0x80 from the start again.
 */
#include <string.h>
#include "musica.h"

/* a channel, as the entries at 0x0fa0, 0x0fb8, 0x0fd0 (the offsets of the Z80 code in the comments) */
typedef struct {
  int dir;                          /* +00 the notes */
  int duracion;                     /* +02 */
  int periodo;                      /* +03 */
  int tablaTono;                    /* +05 */
  int volumen;                      /* +07 */
  int cont2Tono;                    /* +08 */
  int idxTono;                      /* +09 */
  int tablaVol;                     /* +0a */
  int idxVol;                       /* +0c */
  int cont2Vol;                     /* +0d */
  int control;                      /* +0e: bit 0 on, 1/3 noise, 2 hold, 4 hardware envelope, 5 write volume,
                                       6 write period, 7 not a note */
  int limTono;                      /* +0f */
  int limVol;                       /* +10 */
  int contTono;                     /* +11 */
  int contVol;                      /* +12 */
  int deltaTono;                    /* +13 (signed) */
  int deltaVol;                     /* +14 */
} Canal;

static uint8_t *roms;
static Canal can[3];
static int tempo, limiteTempo = 6;  /* 0x0f98 and the value at 0x1086 */
static int periodoRuido;            /* 0x0f9c */
static CanalAY ay[3];

/* the chromatic scale's AY periods, octave 0 (0x0fe5) */
static const uint16_t escala[12] = { 0x0eee, 0x0e18, 0x0d4d, 0x0c8e, 0x0bda, 0x0b2f, 0x0a8f, 0x09f7, 0x0968, 0x08e1,
                                     0x0861, 0x07e9 };

/* the sound effects: data and channel (the entry points 0x0ffd-0x102f) */
static const struct { uint16_t dir; uint8_t canal, siLibre; } efectos[SFX_N] = {
  { 0x1480, 0, 0 }, { 0x1496, 2, 0 }, { 0x13fe, 2, 1 }, { 0x14f3, 0, 0 }, { 0x14ba, 0, 0 }, { 0x1560, 1, 0 },
  { 0x14e7, 1, 0 }, { 0x14b1, 2, 0 }, { 0x149f, 1, 0 }, { 0x1550, 1, 0 }, { 0x14a8, 1, 0 },
};

static int rd(int a) { return roms[a & 0xffff]; }
static int rd16(int a) { return rd(a) | rd(a + 1) << 8; }

void musica_init(uint8_t *r) {
  roms = r;
  memset(can, 0, sizeof can);
  memset(ay, 0, sizeof ay);
  tempo = 0;
}

static void inicia(int c, int dir) {                  /* 0x104f */
  can[c].control = 0x05;
  can[c].dir = dir;
  can[c].duracion = 1;
}

void musica_tune(int t) {
  musica_stop();
  if (t == TUNE_FINAL) {                              /* 0x38a7: the final tune and text, and its parchment */
    memmove(roms + 0x8000, roms + 0x1c000 + 0x2b28, 0x1518);
    memmove(roms + 0x788a, roms + 0x8ed8, 0x600);
    limiteTempo = 0x08;
  } else limiteTempo = 0x0b;                          /* 0x24d8: the first manuscript's */
  inicia(0, 0x8000);
}

void musica_sfx(int s) {
  if (s < 0 || s >= SFX_N) return;
  if (efectos[s].siLibre && can[efectos[s].canal].control) return;   /* 0x1034: only if the channel is free */
  inicia(efectos[s].canal, efectos[s].dir);
}

void musica_stop(void) {                              /* 0x1376 */
  for (int i = 0; i < 3; i++) can[i].control = 0;
  limiteTempo = 6;                                    /* 0x2520: the game's tempo */
  for (int i = 0; i < 3; i++) ay[i].activo = 0;
}

int musica_playing(void) { return (can[0].control | can[1].control | can[2].control) & 1; }
const CanalAY *musica_canales(void) { return ay; }
int musica_ruido(void) { return periodoRuido & 0x1f; }

/* ------------------------------------------------------------------ the tables that shape a note */
static void tabla_tono(Canal *c) {                    /* 0x1231 */
  for (;;) {
    int d = c->tablaTono + c->idxTono, a = rd(d);
    if (a == 0x7f) { c->contTono = c->limTono = c->cont2Tono = 0xff; c->deltaTono = 0; return; }
    if (a == 0x80) { c->idxTono = 0; continue; }
    c->cont2Tono = a;
    c->deltaTono = (int8_t)rd(d + 1);
    c->limTono = c->contTono = rd(d + 2);
    c->idxTono = (c->idxTono + 3) & 0xff;
    return;
  }
}

static void tabla_vol(Canal *c) {                     /* 0x129b */
  for (;;) {
    int d = c->tablaVol + c->idxVol, a = rd(d);
    if (a == 0x7f) { c->contVol = c->limVol = c->cont2Vol = 0xff; c->deltaVol = 0; return; }
    if (a == 0x80) { c->idxVol = 0; continue; }
    if (a & 0x80) {                                   /* the hardware envelope (its shape and period are not used
                                                         by the buzzer: the note simply sounds) */
      c->contVol = rd(d + 3);
      c->cont2Vol = 1;
      c->control |= 0x10;
      c->idxVol = (c->idxVol + 4) & 0xff;
      return;
    }
    c->cont2Vol = a;
    c->deltaVol = rd(d + 1);
    c->limVol = c->contVol = rd(d + 2);
    c->idxVol = (c->idxVol + 3) & 0xff;
    return;
  }
}

static void envolventes(Canal *c) {                   /* 0x1275 */
  if (--c->contVol & 0xff) { c->contVol &= 0xff; return; }
  c->contVol = 0;
  c->cont2Vol = (c->cont2Vol - 1) & 0xff;
  if (c->cont2Vol == 0) tabla_vol(c);
  c->control |= 0x20;
  c->contVol = c->limVol;
  if (c->control & 0x10) return;
  c->volumen = (c->volumen + c->deltaVol) & 0x0f;
}

/* ------------------------------------------------------------------ a channel, one interrupt (0x114c) */
static void procesa(int n) {
  Canal *c = &can[n];
  if (!(c->control & 1)) return;
  c->control &= 0x87;
  if (tempo == 0) {
    c->duracion = (c->duracion - 1) & 0xff;
    if (c->duracion == 0) {
      c->control = 0x01;
      int d = c->dir;
      for (int guard = 0; guard < 64; guard++) {      /* the commands (0x1306), then the note */
        int b = rd(d), p = rd16(d + 1);
        if (b == 0xfe) { d += 3; inicia(1, p); continue; }
        if (b == 0xfd) { d += 3; inicia(2, p); continue; }
        if (b == 0xfb) { d += 3; c->tablaTono = p; continue; }
        if (b == 0xfc) { d += 3; continue; }
        if (b == 0xfa) { d += 3; c->tablaVol = p; continue; }
        if (b == 0xf9) { d = p; continue; }
        break;
      }
      if (rd(d) == 0xff) { c->control = 0; ay[n].activo = 0; return; }
      c->contTono = c->cont2Tono = c->contVol = c->cont2Vol = 1;
      c->idxVol = c->idxTono = 0;
      int nota = rd(d++);
      c->duracion = rd(d++);
      if (nota & 0x80) { periodoRuido = rd(d++); c->control |= 0x0a; }
      c->volumen = 0;
      c->dir = d;
      c->control |= 0x80;
      if ((nota & 0x0f) != 0x0f) {
        c->control &= ~0x80;
        int idx = (nota & 0x0f) % 12;
        c->periodo = escala[idx] >> ((nota >> 4) & 7);
      }
    }
  }
  if (c->control & 0x80) return;                      /* 0x11f7: a rest */
  if (c->control & 0x04) return;
  envolventes(c);
  c->contTono = (c->contTono - 1) & 0xff;
  if (c->contTono) return;
  c->cont2Tono = (c->cont2Tono - 1) & 0xff;
  if (c->cont2Tono == 0) tabla_tono(c);
  c->contTono = c->limTono;
  c->periodo = (c->periodo + c->deltaTono) & 0xffff;
  c->control |= 0x40;
}

void musica_tick(void) {                              /* 0x1060 */
  if (!roms || !musica_playing()) return;
  tempo = (tempo - 1 < 0) ? limiteTempo : tempo - 1;
  for (int i = 0; i < 3; i++) procesa(i);
  for (int i = 0; i < 3; i++) {                       /* what the chip has now (0x10d0) */
    Canal *c = &can[i];
    CanalAY *a = &ay[i];
    a->activo = (c->control & 1) && !(c->control & 0x80);
    a->periodo = c->periodo & 0x0fff;
    a->volumen = (c->control & 0x10) ? 15 : c->volumen;
    a->ruido = (c->control & 0x0a) == 0x0a;
    a->tono = 1;
  }
}
