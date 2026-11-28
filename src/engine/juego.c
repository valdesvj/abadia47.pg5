/*
 * ABADIA47 - the game: its memory, the mirrored graphics, the characters, the main loop, the start and the end.
 * C translation of VIGASOCO's Abadia driver (Juego.cpp, MotorGrafico::actualizaPersonajes) by Manuel Abadia, (c)
 * 2003-2005 the VIGASOCO Project Team - VIGASOCO's licence (LICENSE), credits in NOTICE.
 *
 * One frame, in Juego::run's order: the mirror, the pause, time, the end of the investigation, the book, the
 * scoreboard's hour, the day's actions, the camera, the room, objects, doors, the 8 characters, the lamp's light,
 * the reflections, the drawing. The phrases scroll at the game's 300 Hz interrupts: 0x24 of them a frame.
 * Left out: VIGASOCO's own menus (languages, save slots, information mode); saving is step 9.
 */
#include <stdlib.h>
#include <string.h>
#include "cpc.h"
#include "frases.h"
#include "plat.h"
#include "generador.h"
#include "motor.h"
#include "personaje.h"
#include "entidades.h"
#include "buscador.h"
#include "logica.h"
#include "marcador.h"
#include "monjes.h"
#include "pergamino.h"
#include "juego.h"

uint8_t *abadia_roms;

static Sprite *spr;                 /* MAX_SPRITES (heap) */
static Personaje *pj;               /* NUM_PERSONAJES (heap) */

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
  if (!pj) pj = calloc(NUM_PERSONAJES, sizeof *pj);
  if (!spr || !pj || sprites_init() || motor_init(roms) || buscador_init()) return -1;
  graficos_flipeados();
  memset(spr, 0, MAX_SPRITES * sizeof *spr);
  motor.numSprites = MAX_SPRITES;
  for (int i = 0; i < MAX_SPRITES; i++) motor.sprites[i] = &spr[i];
  monjes_crea(pj, spr);
  sprite_luz_init(&spr[SPR_LUZ]);
  logica_desp_habitacion_espejo();
  logica_inicia();
  return 0;
}

/* the followed character changed room: the room, the heights, the doors, objects and characters seen */
static void cambio_pantalla(int forzar) {
  if (!motor_cambio_pantalla(&motor_personaje->e, forzar)) return;
  ent_actualiza_puertas();
  ent_actualiza_objetos();
  for (int i = 0; i < NUM_PERSONAJES; i++) {
    Personaje *p = personajes[i];
    int px, py, prof = motor_coord_camara(&p->e, &px, &py);
    if (prof != -1) pers_visible(p, px, py, prof);
    else p->e.sprite->esVisible = 0;
    pers_marca(p, &motor.rejilla, p->valorPosicion);
  }
}

static void limpia_area_juego(int ink) {
  marcador_rect(0, 0, 32, 160, 3);
  marcador_rect(32, 0, 256, 160, ink);
  marcador_rect(288, 0, 32, 160, 3);
}

static void reinicia_pantalla(void) {
  limpia_area_juego(0);
  marcador_dibuja();
  motor.posXPantalla = motor.posYPantalla = -1;
  marcador_dibuja_objetos(personajes[GUILLERMO]->objetos, 0xff);
  marcador_muestra_dia_y_momento();
  marcador_decrementa_obsequium(0);
  marcador_limpia_area_frases();
}

/* the lamp's light follows Adso in the dark library */
static int actualiza_luz(void) {
  Personaje *adso = personajes[ADSO];
  Sprite *luz = &spr[SPR_LUZ];
  luz->esVisible = 0;
  if (motor.pantallaIluminada) return 0;
  if (!adso->e.sprite->esVisible) {
    for (int i = 0; i < MAX_SPRITES; i++) if (spr[i].esVisible) spr[i].haCambiado = 0;
    return 0;
  }
  sprite_luz_ajusta(luz, adso->e.sprite, adso->flipX);
  return (adso->objetos & LAMPARA) != 0;
}

/* a frame's wait, and the phrases at the game's interrupts; 1 if the calculator is switching off */
static int espera_frame(int ms) {
  for (int i = 0; i < JUEGO_TICKS; i++) frases_procesa();
  return plat_sleep(ms);
}

/* waits for a button to go down and up; 1 to leave */
static int espera_boton(void) {
  for (int fase = 0; fase < 2; fase++)
    for (;;) {
      plat_input_update();
      if (plat_held(IN_QUIT)) return 1;
      int b = plat_held(IN_BUTTON1) || plat_held(IN_SPACE);
      if (fase == 0 ? b : !b) break;
      if (plat_sleep(20)) return 1;
    }
  return 0;
}

/* ------------------------------------------------------------------ saving and loading (step 9)
   A snapshot of the logic, the 8 characters, the doors and the objects, with the sizes of the structs to refuse a
   file written by another build. The pointers are not taken from the file: each keeps its live value. */
#define GUARDADO_MAGIA 0x37344241u                    /* "AB47" */
typedef struct { uint32_t magia, version, tamLogica, tamPers, tamPuerta, tamObjeto; } Cabecera;
#define GUARDADO_TAM (sizeof(Cabecera) + sizeof(Logica) + NUM_PERSONAJES * sizeof(Personaje) + \
                      NUM_PUERTAS * sizeof(Puerta) + NUM_OBJETOS * (sizeof(Objeto) + 1))
_Static_assert(GUARDADO_TAM <= 8192, "the saved game must fit the sprite mixer's buffer");
uint8_t *sprites_buffer(void);                        /* sprites.c */

static int guarda(void) {
  uint8_t *b = sprites_buffer(), *p = b;
  Cabecera c = { GUARDADO_MAGIA, 1, sizeof(Logica), sizeof(Personaje), sizeof(Puerta), sizeof(Objeto) };
  memcpy(p, &c, sizeof c); p += sizeof c;
  memcpy(p, &logica, sizeof logica); p += sizeof logica;
  for (int i = 0; i < NUM_PERSONAJES; i++) { memcpy(p, personajes[i], sizeof(Personaje)); p += sizeof(Personaje); }
  memcpy(p, puertas, sizeof puertas); p += sizeof puertas;
  memcpy(p, objetos, sizeof objetos); p += sizeof objetos;
  for (int i = 0; i < NUM_OBJETOS; i++) {             /* who has each object */
    int k = -1;
    for (int j = 0; j < NUM_PERSONAJES; j++) if (objetos[i].personaje == personajes[j]) k = j;
    *p++ = (uint8_t)k;
  }
  return plat_save(b, (int)(p - b));
}

static int carga(void) {
  uint8_t *b = sprites_buffer(), *p = b;
  if (plat_load(b, 8192) != (int)GUARDADO_TAM) return -1;
  Cabecera c;
  memcpy(&c, p, sizeof c); p += sizeof c;
  if (c.magia != GUARDADO_MAGIA || c.version != 1 || c.tamLogica != sizeof(Logica) || c.tamPers != sizeof(Personaje) ||
      c.tamPuerta != sizeof(Puerta) || c.tamObjeto != sizeof(Objeto)) return -1;
  memcpy(&logica, p, sizeof logica); p += sizeof logica;
  for (int i = 0; i < NUM_PERSONAJES; i++) {
    Personaje *v = personajes[i], vivo = *v;
    memcpy(v, p, sizeof(Personaje)); p += sizeof(Personaje);
    v->e.sprite = vivo.e.sprite; v->animacion = vivo.animacion; v->posiciones = vivo.posiciones;
    v->run = vivo.run; v->ejecutaMovimiento = vivo.ejecutaMovimiento;
    v->avanzaAnimacionOMueve = vivo.avanzaAnimacionOMueve; v->piensa = vivo.piensa;
  }
  for (int i = 0; i < NUM_PUERTAS; i++) {
    Sprite *s = puertas[i].e.sprite;
    memcpy(&puertas[i], p, sizeof(Puerta)); p += sizeof(Puerta);
    puertas[i].e.sprite = s;
  }
  for (int i = 0; i < NUM_OBJETOS; i++) {
    Sprite *s = objetos[i].e.sprite;
    memcpy(&objetos[i], p, sizeof(Objeto)); p += sizeof(Objeto);
    objetos[i].e.sprite = s;
  }
  for (int i = 0; i < NUM_OBJETOS; i++) {
    int k = (int8_t)*p++;
    objetos[i].personaje = (k >= 0 && k < NUM_PERSONAJES) ? personajes[k] : 0;
  }
  for (int i = 0; i < MAX_SPRITES; i++) { spr[i].esVisible = 0; spr[i].haCambiado = 0; spr[i].desaparece = 0; }
  logica_restaura_roms();
  motor_personaje = personajes[logica.numPersonajeCamara & 0x7f];
  buscador.generadoCamino = 0;
  frases_inicia();
  return 0;
}

/* the pause menu: 0 play on, 2 leave */
static int pausa(void) {
  const char *estado = "";
  for (;;) {
    int a = plat_pausa(estado);
    if (a == PAUSA_SALIR) return 2;
    if (a == PAUSA_SEGUIR) return 0;
    if (a == PAUSA_GUARDAR) estado = guarda() ? "Could not save the game." : "Saved.  <- or ENTER: play on";
    if (a == PAUSA_CARGAR) {
      if (carga()) estado = "No saved game (or another version's).";
      else { reinicia_pantalla(); return 0; }
    }
  }
}

/* Guillermo is dead or the investigation ended: the percentage solved, or the last manuscript.
   0 go on, 1 a new game, 2 leave */
static int fin_investigacion(void) {
  if (!logica.haFracasado) return 0;
  logica.numPersonajeCamara = 0x80;
  if (mostrandoFrase) return 0;
  limpia_area_juego(3);
  int porc = logica_porcentaje_mision();
  if (porc < 0) {                                     /* solved: the last manuscript, for ever */
    plat_sound(SND_FINAL);
    for (;;) if (pergamino_muestra(abadia_roms, manuscrito_final(abadia_roms))) return 2;
  }
  /* the percentage, in the game's font (the screen's own words are not in this repository: docs/PORTING.md) */
  char s[3] = { (char)('0' + porc / 10 % 10), (char)('0' + porc % 10), 0 };
  marcador_imprime(s, 152, 64, 2, 3);
  return espera_boton() ? 2 : 1;
}

void juego_nueva_partida(int inicia) {
  if (inicia) logica_inicia();
  reinicia_pantalla();
}

int juego_frame(void) {
  plat_input_update();
  if (plat_held(IN_QUIT)) return 2;
  if (plat_pressed(IN_ZOOM)) plat_zoom();
  Personaje *g = personajes[GUILLERMO];
  buscador.contadorAnimGuillermo = g->contadorAnimacion;
  logica_comprueba_abre_espejo();
  if (plat_pressed(IN_PAUSE) && pausa()) return 2;
  logica_actualiza_variables_tiempo();
  int fin = fin_investigacion();
  if (fin) return fin;
  logica_comprueba_lectura_libro();
  marcador_scroll_momento_dia();
  logica_ejecuta_acciones_momento_dia();
  logica_comprueba_bonus_y_camara();
  cambio_pantalla(0);
  ent_coger_dejar(personajes, NUM_PERSONAJES, plat_held(IN_BUTTON1));
  ent_abrir_cerrar(personajes, NUM_PERSONAJES);
  for (int i = 0; i < NUM_PERSONAJES; i++) personajes[i]->run(personajes[i]);
  buscador.generadoCamino = 0;
  int luz = actualiza_luz();
  logica_reflejo_espejo();
  motor_dibuja_pantalla();
  motor_dibuja_sprites(luz);
  if (espera_frame(JUEGO_FRAME_MS)) return 2;
  if (g->contadorAnimacion == 1) plat_sound(SND_PASOS);
  return 0;
}

int juego_run(void) {
  /* the title picture, 5 seconds (or a button) */
  cpc_set_palette(PAL_INTRO, 16);
  cpc_show_mode0(abadia_roms - 0x4000);
  plat_input_update();
  for (int t = 0; t < 5000; t += 50) {
    if (plat_sleep(50)) return 1;
    plat_input_update();
    if (plat_held(IN_QUIT)) return 1;
    if (plat_pressed(IN_BUTTON1) || plat_pressed(IN_SPACE)) break;
  }
  marcador_limpia_area();
  plat_sound(SND_INICIO);
  if (pergamino_muestra(abadia_roms, manuscrito_inicio(abadia_roms))) return 1;
  cpc_set_palette(PAL_GAME[PAL_BLACK], 4);
  for (;;) { plat_input_update(); if (!plat_held(IN_BUTTON1)) break; if (plat_sleep(20)) return 1; }
  marcador_limpia_area();
  for (int primera = 1;; primera = 0) {
    juego_nueva_partida(!primera);
    int r;
    while ((r = juego_frame()) == 0) {}
    if (r == 2) return 1;
  }
}

/* Guillermo alone, as before the monks (F5 WALK, the test of the rooms and doors) */
int juego_paseo(void) {
  logica_inicia();
  for (int i = 1; i < NUM_PERSONAJES; i++) personajes[i]->e.posX = personajes[i]->e.posY = personajes[i]->e.altura = 0;
  cpc_set_palette(PAL_GAME[PAL_DAY], 4);
  for (int j = 0; j < CPC_H; j++) for (int i = 0; i < CPC_W; i++) cpc_mode1(i, j, 3);
  Personaje *g = personajes[GUILLERMO];
  motor_personaje = g;
  cambio_pantalla(1);
  for (;;) {
    plat_input_update();
    if (plat_held(IN_QUIT)) return 1;
    if (plat_pressed(IN_ZOOM)) plat_zoom();
    cambio_pantalla(0);
    ent_coger_dejar(personajes, 1, plat_held(IN_BUTTON1));
    ent_abrir_cerrar(personajes, 1);
    g->run(g);
    motor_dibuja_pantalla();
    motor_dibuja_sprites(0);
    if (espera_frame(JUEGO_FRAME_MS)) return 1;
  }
}

void juego_free(void) {
  buscador_free(); sprites_free(); gen_free();
  free(spr); spr = NULL;
  free(pj); pj = NULL;
}
