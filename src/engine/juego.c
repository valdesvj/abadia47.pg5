/*
 * ABADIA47 - the game: its memory, the mirrored graphics, the main loop.
 * C translation of VIGASOCO's Abadia driver (Juego.cpp) by Manuel Abadia, (c) 2003-2005 the VIGASOCO Project Team -
 * VIGASOCO's licence (LICENSE), credits in NOTICE.
 *
 * Guillermo walks through the abbey, opens the doors he may and picks up and leaves objects (the other characters:
 * docs/PORTING.md, steps 2-3).
 */
#include <stdlib.h>
#include <string.h>
#include "cpc.h"
#include "plat.h"
#include "generador.h"
#include "motor.h"
#include "personaje.h"
#include "entidades.h"
#include "juego.h"

uint8_t *abadia_roms;

static Sprite *spr;                 /* MAX_SPRITES (heap) */
static Personaje guillermo;
static Personaje *personajes[1] = { &guillermo };   /* Adso and the monks: steps 2-3 */
#define NUM_PERS 1

/* the graphics that face both ways, mirrored into the game's memory 0xc000 after them (as the Amstrad does) */
static void flipea(const uint8_t *t, int src, int ancho, int bytes) {
  uint8_t *d = abadia_roms + src + 0xc000;
  memcpy(d, abadia_roms + src, (size_t)bytes);
  int lineas = bytes / ancho, n = (ancho + 1) / 2;
  for (int j = 0; j < lineas; j++, d += ancho) {
    uint8_t *a = d, *b = d + ancho - 1;
    for (int i = 0; i < n; i++, a++, b--) { uint8_t x = *a; *a = t[*b]; *b = t[x]; }
  }
}

static void graficos_flipeados(void) {
  uint8_t t[256];
  for (int i = 0; i < 256; i++) {                     /* a byte's 4 pixels in the other order */
    int v = 0;
    for (int k = 0; k < 4; k++) {
      int c = cpc_unpack1((uint8_t)i, 3 - k);
      v |= (c & 1) << (7 - k) | (c >> 1 & 1) << (3 - k);
    }
    t[i] = (uint8_t)v;
  }
  flipea(t, 0x0a300, 5, 0x366);                       /* Guillermo */
  flipea(t, 0x0a666, 4, 0x084);
  flipea(t, 0x0a6ea, 5, 0x1db);                       /* Adso */
  flipea(t, 0x0a8c5, 4, 0x168);
  flipea(t, 0x0ab59, 5, 0x2d5);                       /* the monks' habits */
  flipea(t, 0x0b103, 5, 0x2bc);                       /* the monks' faces */
  flipea(t, 0x0aa49, 6, 0x0f0);                       /* the doors */
}

int juego_init(uint8_t *roms) {
  abadia_roms = roms;
  if (!spr) spr = calloc(MAX_SPRITES, sizeof *spr);
  if (!spr || sprites_init() || motor_init(roms)) return -1;
  graficos_flipeados();
  memset(spr, 0, MAX_SPRITES * sizeof *spr);
  motor.numSprites = MAX_SPRITES;
  for (int i = 0; i < MAX_SPRITES; i++) motor.sprites[i] = &spr[i];
  pers_init(&guillermo, &spr[0], ANIM_GUILLERMO, 8);
  guillermo.e.posX = 0x88; guillermo.e.posY = 0xa8; guillermo.e.altura = 0;   /* where the game starts */
  guillermo.incrPosY = 2;
  guillermo.objetos = GAFAS;
  guillermo.mascaraObjetos = LIBRO | GUANTES | GAFAS | PERGAMINO | LLAVE1 | LLAVE2;
  guillermo.permisosPuertas = 0x08;
  ent_init(&spr[SPR_PUERTAS], &spr[SPR_OBJETOS], &guillermo);
  return 0;
}

/* the followed character changed room: the room, the heights, the characters seen */
static void cambio_pantalla(int forzar) {
  if (!motor_cambio_pantalla(&guillermo.e, forzar)) return;
  ent_actualiza_puertas();
  ent_actualiza_objetos();
  int px, py, prof = motor_coord_camara(&guillermo.e, &px, &py);
  if (prof != -1) pers_visible(&guillermo, px, py, prof);
  else guillermo.e.sprite->esVisible = 0;
  pers_marca(&guillermo, guillermo.valorPosicion);
}

int juego_paseo(void) {
  cpc_set_palette(PAL_GAME[PAL_DAY], 4);
  for (int j = 0; j < CPC_H; j++) for (int i = 0; i < CPC_W; i++) cpc_mode1(i, j, 3);
  cambio_pantalla(1);
  for (;;) {
    plat_input_update();
    if (plat_held(IN_QUIT)) return 1;
    if (plat_pressed(IN_ZOOM)) plat_zoom();
    cambio_pantalla(0);
    ent_coger_dejar(personajes, NUM_PERS, plat_held(IN_BUTTON1));
    ent_abrir_cerrar(personajes, NUM_PERS);
    guillermo_run(&guillermo);
    motor_dibuja_pantalla();
    motor_dibuja_sprites();
    if (plat_sleep(JUEGO_FRAME_MS)) return 1;
  }
}

void juego_free(void) { sprites_free(); gen_free(); free(spr); spr = NULL; }
