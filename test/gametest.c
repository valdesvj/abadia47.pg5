/*
 * ABADIA47 PC test of the whole game loop. (C) 2026 Victor Valdes - MIT (LICENSE.MIT)
 *
 * Runs the game frame by frame (juego_frame) with random keys, stepping through every hour of the 7 days so each
 * monk's every branch runs, built with the address and undefined-behaviour sanitizers (make test):
 *   - without a disk, on an empty flat abbey (the game's memory zeros, the tables ended): nothing may crash or hang;
 *   - with the player's disk (make test DSK=...): the same on the real abbey, and the characters must move. Only
 *     numbers are printed, no text of the game.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cpc.h"
#include "dsk.h"
#include "plat.h"
#include "motor.h"
#include "personaje.h"
#include "entidades.h"
#include "logica.h"
#include "juego.h"
#include "buscador.h"

static int fails;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL: " __VA_ARGS__); printf("\n"); fails++; } } while (0)

/* engine/plat.h: random keys */
static uint8_t held[IN_N], prev[IN_N];
static unsigned semilla = 12345;
static unsigned rnd(void) { semilla = semilla * 1103515245u + 12345u; return semilla >> 16; }
static long sleeps;
static int pausar;
void plat_input_update(void) {
  memcpy(prev, held, sizeof held);
  memset(held, 0, sizeof held);
  unsigned r = rnd() % 100;
  if (r < 55) held[IN_UP] = 1;
  else if (r < 65) held[IN_LEFT] = 1;
  else if (r < 75) held[IN_RIGHT] = 1;
  else if (r < 78) held[IN_DOWN] = 1;
  else if (r < 81) held[IN_BUTTON1] = 1;
  else if (r < 82) { held[IN_Q] = 1; held[IN_R] = 1; }
  else if (r < 84) held[IN_SI] = 1;
  else if (r < 86) held[IN_NO] = 1;
  if (pausar) { memset(held, 0, sizeof held); held[IN_PAUSE] = 1; pausar = 0; }
}
int  plat_held(int in) { return in != IN_QUIT && held[in]; }
int  plat_pressed(int in) { return plat_held(in) && !prev[in]; }
int  plat_sleep(int ms) { (void)ms; return ++sleeps > 50000000L; }
void plat_zoom(void) {}
void plat_sound(int e) { (void)e; }
void plat_music(int t) { (void)t; }
void plat_sound_off(void) {}
/* the pause menu answers as the test says; the saved game is kept in memory */
static int respuestas[4], nrespuestas;
static uint8_t guardado[8192];
static int lguardado = -1;
int plat_pausa(const char *e) { (void)e; return nrespuestas ? respuestas[--nrespuestas] : PAUSA_SEGUIR; }
int plat_save(const void *b, int n) { memcpy(guardado, b, (size_t)n); lguardado = n; return 0; }
int plat_load(void *b, int n) { if (lguardado < 0 || lguardado > n) return -1; memcpy(b, guardado, (size_t)lguardado); return lguardado; }
uint32_t plat_ms(void) { return rnd(); }

static int file_rd(void *ctx, uint32_t off, void *dst, uint32_t n) {
  FILE *f = ctx; return fseek(f, (long)off, SEEK_SET) || fread(dst, 1, n, f) != n;
}

/* the frames; every 'hora' frames the next hour of the day; returns how many positions Guillermo and the monks
   walked */
static long juega(int frames, int hora) {
  long pasos = 0;
  int x[NUM_PERSONAJES], y[NUM_PERSONAJES], partidas = 0, dias = 0;
  for (int i = 0; i < NUM_PERSONAJES; i++) { x[i] = personajes[i]->e.posX; y[i] = personajes[i]->e.posY; }
  for (int f = 0; f < frames; f++) {
    int r = juego_frame();
    if (r == 2) { CHECK(0, "the game left by itself at frame %d", f); break; }
    if (r == 1) { partidas++; juego_nueva_partida(1); }
    if (hora && f % hora == hora - 1) {             /* the next hour, as when the abbot says so */
      int d = logica.dia;
      logica.haFracasado = 0;
      logica.avanzarMomentoDia = 1;
      if (logica.dia != d) dias++;
    }
    for (int i = 0; i < NUM_PERSONAJES; i++) {
      Personaje *p = personajes[i];
      if (p->e.posX != x[i] || p->e.posY != y[i]) pasos++;
      x[i] = p->e.posX; y[i] = p->e.posY;
      CHECK(p->e.orientacion >= 0 && p->e.orientacion < 4, "character %d: orientation %d", i, p->e.orientacion);
      CHECK(p->posAcciones >= 0 && p->posAcciones <= 0x30, "character %d: command buffer at %d", i, p->posAcciones);
    }
    CHECK(logica.dia >= 1 && logica.dia <= 7 && logica.momentoDia >= 0 && logica.momentoDia <= 6,
          "day %d hour %d", logica.dia, logica.momentoDia);
    if (fails > 10) break;
  }
  printf("  %d frames: %ld steps, %d new games, day %d hour %d, obsequium %d, bonus %04x\n",
         frames, pasos, partidas, logica.dia, logica.momentoDia, logica.obsequium, logica.bonus);
  return pasos;
}

/* save, play on, load: everything as it was */
typedef struct { int x[NUM_PERSONAJES], y[NUM_PERSONAJES], h[NUM_PERSONAJES], e[NUM_PERSONAJES], obj[NUM_PERSONAJES];
                 int dia, momento, obsequium, puerta[NUM_PUERTAS], ox[NUM_OBJETOS]; } Foto;
static void foto(Foto *f) {
  memset(f, 0, sizeof *f);
  for (int i = 0; i < NUM_PERSONAJES; i++) {
    Personaje *p = personajes[i];
    f->x[i] = p->e.posX; f->y[i] = p->e.posY; f->h[i] = p->e.altura; f->e[i] = p->estado; f->obj[i] = p->objetos;
  }
  f->dia = logica.dia; f->momento = logica.momentoDia; f->obsequium = logica.obsequium;
  for (int i = 0; i < NUM_PUERTAS; i++) f->puerta[i] = puertas[i].estaAbierta | puertas[i].e.orientacion << 1;
  for (int i = 0; i < NUM_OBJETOS; i++) f->ox[i] = objetos[i].e.posX << 8 | objetos[i].seHaCogido;
}

static void prueba_guardar(void) {
  Foto antes, despues, otra;
  pausar = 1; respuestas[0] = PAUSA_SEGUIR; respuestas[1] = PAUSA_GUARDAR; nrespuestas = 2;
  juego_frame();
  CHECK(lguardado > 0, "nothing saved");
  foto(&antes);
  for (int f = 0; f < 400; f++) if (juego_frame() == 1) juego_nueva_partida(1);
  foto(&otra);
  CHECK(memcmp(&antes, &otra, sizeof antes) != 0, "nothing changed in 400 frames: the test proves nothing");
  pausar = 1; respuestas[0] = PAUSA_CARGAR; nrespuestas = 1;
  int r = juego_frame();
  (void)r;
  /* the frame went on after loading: compare what a frame can't change much: the day, the objects, the doors */
  foto(&despues);
  CHECK(despues.dia == antes.dia && despues.momento == antes.momento, "the day and hour after loading");
  CHECK(memcmp(despues.obj, antes.obj, sizeof antes.obj) == 0, "the characters' objects after loading");
  int lejos = 0;
  for (int i = 0; i < NUM_PERSONAJES; i++)
    if (abs(despues.x[i] - antes.x[i]) > 2 || abs(despues.y[i] - antes.y[i]) > 2) lejos++;
  CHECK(lejos == 0, "%d characters not where they were saved", lejos);
  printf("  saved %d bytes and loaded them back\n", lguardado);
}

int main(int argc, char **argv) {
  const char *dsk = argc > 1 && argv[1][0] ? argv[1] : NULL;
  uint8_t *img = calloc(1, DSK_IMAGE_SIZE + 0x1000);
  if (!img || cpc_init()) { printf("no memory\n"); return 1; }
  uint8_t *roms = img + 0x4000;

  /* 1. an empty abbey */
  roms[0x18a00] = roms[0x18f00] = roms[0x19080] = roms[0x19056] = 0xff;   /* no heights */
  for (int d = 0x1c000; d + 1 < 0x20000; d += 2) { roms[d] = 2; roms[d + 1] = 0xff; }   /* empty rooms */
  memset(roms + 0xbb00, 0xff, 0x100);              /* empty phrases */
  CHECK(juego_init(roms) == 0, "juego_init");
  juego_nueva_partida(0);
  printf("an empty abbey:\n");
  juega(30000, 400);
  prueba_guardar();
  juego_free();

  /* 2. the player's abbey */
  if (dsk) {
    FILE *f = fopen(dsk, "rb");
    uint8_t *work = malloc(DSK_WORK_SIZE);
    memset(img, 0, DSK_IMAGE_SIZE);
    int e = f && work ? dsk_load(file_rd, f, img, work) : DSK_EREAD;
    CHECK(e == DSK_OK, "dsk_load: %s", dsk_error(e));
    if (!e) {
      /* where the game keeps the floors' room maps that VIGASOCO has as a table (only addresses are printed):
         the doors' bits may differ, so they're left out of the comparison */
      for (int planta = 0; planta < 3; planta++) {
        const uint8_t *m = buscador_mapa_vigasoco(planta);
        int donde = -1;
        static const uint8_t conPuerta[12] = { 0x35, 0x36, 0x1b, 0x2b, 0x56, 0x66, 0x29, 0x2a, 0x27, 0x28, 0x75, 0x76 };
        for (int a = 0; a + 256 <= 0x20000 && donde < 0; a++) {
          int k = 0;
          for (; k < 256; k++) {
            int dif = roms[a + k] ^ m[k];
            if (planta == 0 && memchr(conPuerta, k, sizeof conPuerta)) dif &= 0xf0;   /* a door's bits may differ */
            if (dif) break;
          }
          if (k == 256) donde = a;
        }
        if (donde >= 0) printf("  floor %d's room map: at 0x%05x in the game's memory\n", planta, donde);
        else printf("  floor %d's room map: not found as VIGASOCO's table\n", planta);
      }
      CHECK(juego_init(roms) == 0, "juego_init");
      juego_nueva_partida(0);
      printf("the game's abbey:\n");
      long pasos = juega(60000, 600);
      CHECK(pasos > 1000, "the characters hardly moved: %ld steps", pasos);
      juego_free();
    }
    if (f) fclose(f);
    free(work);
  } else printf("(no DSK= given: the game's own abbey not tested)\n");

  cpc_free(); free(img);
  printf(fails ? "%d failed\n" : "the game loop: all passed\n", fails);
  return fails != 0;
}
