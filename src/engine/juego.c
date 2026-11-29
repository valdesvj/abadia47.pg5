/*
 * ABADIA47 - the game: its memory, the mirrored graphics, the characters, the main loop.
 * C translation of VIGASOCO's Abadia driver (Juego.cpp) by Manuel Abadia, (c) 2003-2005 the VIGASOCO Project Team -
 * VIGASOCO's licence (LICENSE), credits in NOTICE.
 *
 * A frame, in the game's order (Juego::run): time, the book, the hour's name scrolling, the hour's events, the
 * camera, a change of room, objects, doors, the characters, then the room and the sprites; 0x24 Amstrad
 * interrupts (120 ms) a frame.
 */
#include <stdlib.h>
#include <string.h>
#include "cpc.h"
#include "plat.h"
#include "generador.h"
#include "motor.h"
#include "personaje.h"
#include "entidades.h"
#include "buscador.h"
#include "personajes.h"
#include "marcador.h"
#include "musica.h"
#include "frases.h"
#include "logica.h"
#include "juego.h"

uint8_t *abadia_roms;

enum { SPR_GUILLERMO, SPR_ADSO, SPR_MONJES, SPR_PUERTAS = 8, SPR_OBJETOS = SPR_PUERTAS + NUM_PUERTAS,
       SPR_REFLEJOS = SPR_OBJETOS + NUM_OBJETOS, SPR_LUZ = SPR_REFLEJOS + 2, SPR_TOTAL = SPR_LUZ + 1 };

typedef struct {
  Sprite spr[MAX_SPRITES];
  Personaje guillermo;
  Adso adso;
  Malaquias malaquias;
  Abad abad;
  Berengario berengario;
  Severino severino;
  Jorge jorge;
  Bernardo bernardo;
} Estado;
static Estado *st;                    /* on the heap (static RAM is 8 KB) */
void *juego_estado(int *tam) { *tam = (int)sizeof *st; return st; }

void logica_inicia(uint8_t *roms);
void logica_lectura_libro(void);
void logica_tiempo(void);
void logica_acciones_momento(void);
void logica_camara(void);
void logica_espejo_init(uint8_t *roms);
void logica_abre_espejo(uint8_t *roms);
void logica_reflejo(Sprite *s0, Sprite *s1);
void logica_coger_dejar(void);
int  monjes_init(Malaquias *, Abad *, Berengario *, Severino *, Jorge *, Bernardo *, Sprite *, uint8_t *);
void monjes_free(void);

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
  for (int i = 0; i < 256; i++) {
    int v = 0;
    for (int k = 0; k < 4; k++) { int c = cpc_unpack1((uint8_t)i, 3 - k); v |= (c & 1) << (7 - k) | (c >> 1 & 1) << (3 - k); }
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
  if (!st) st = calloc(1, sizeof *st);
  if (!st || sprites_init() || motor_init(roms) || buscador_init(roms)) return -1;
  memset(st, 0, sizeof *st);
  graficos_flipeados();
  musica_init(roms);
  frases_init();
  memset(&logica, 0, sizeof logica);
  motor.numSprites = SPR_TOTAL;
  for (int i = 0; i < SPR_TOTAL; i++) motor.sprites[i] = &st->spr[i];
  pers_init(&st->guillermo, &st->spr[SPR_GUILLERMO], ANIM_GUILLERMO, 8);
  adso_init(&st->adso, &st->spr[SPR_ADSO], roms);
  if (monjes_init(&st->malaquias, &st->abad, &st->berengario, &st->severino, &st->jorge, &st->bernardo,
                  &st->spr[SPR_MONJES], roms)) return -1;
  Personaje **p = logica.personajes;
  p[0] = &st->guillermo; p[1] = &st->adso.ia.p; p[2] = &st->malaquias.ia.p; p[3] = &st->abad.ia.p;
  p[4] = &st->berengario.ia.p; p[5] = &st->severino.ia.p; p[6] = &st->jorge.ia.p; p[7] = &st->bernardo.ia.p;
  logica.numPersonajes = NUM_PERSONAJES;
  ent_init(roms, &st->spr[SPR_PUERTAS], &st->spr[SPR_OBJETOS], &st->guillermo);
  logica_inicia(roms);
  logica_espejo_init(roms);
  motor.luz = &st->spr[SPR_LUZ];
  st->spr[SPR_LUZ].luz = 1;
#ifdef ABADIA47_SIM
  {                                                   /* the simulator only: ABADIA47_POS=x,y,height,orientation */
    extern char *getenv(const char *);
    extern int sscanf(const char *, const char *, ...);
    const char *pos = getenv("ABADIA47_POS");
    int x, y, h, o = 0;
    if (pos && sscanf(pos, "%x,%x,%x,%d", &x, &y, &h, &o) >= 3) {
      Personaje *g = &st->guillermo;
      g->e.posX = x; g->e.posY = y; g->e.altura = h; g->e.orientacion = o & 3;
      Personaje *a = &st->adso.ia.p;                   /* Adso beside him, with the lamp */
      a->e.posX = x - 2; a->e.posY = y + 2; a->e.altura = h;
      if (getenv("ABADIA47_LAMP")) a->objetos |= LAMPARA;
    }
  }
#endif
  return 0;
}

static Personaje *seguido(void) { return logica.personajes[logica.numPersonajeCamara & 7]; }

/* the followed character changed room (MotorGrafico::compruebaCambioPantalla) */
static void cambio_pantalla(int forzar) {
  if (!motor_cambio_pantalla(&seguido()->e, forzar)) return;
  for (int i = 0; i < NUM_PERSONAJES; i++) {
    Personaje *p = logica.personajes[i];
    int px, py, prof = motor_coord_camara(&p->e, &px, &py);
    if (prof != -1) pers_visible(p, px, py, prof);
    else p->e.sprite->esVisible = 0;
    pers_marca(p, p->valorPosicion);
  }
  ent_actualiza_pantalla();
}

/* the lamp's light follows Adso in a dark room (Juego::actualizaLuz) */
static void luz(void) {
  Sprite *l = &st->spr[SPR_LUZ], *a = st->adso.ia.p.e.sprite;
  l->esVisible = 0;
  motor.luzVisible = 0;
  if (motor.pantallaIluminada) return;
  if (!a->esVisible) {
    for (int i = 0; i < motor.numSprites; i++) if (motor.sprites[i]->esVisible) motor.sprites[i]->haCambiado = 0;
    return;
  }
  sprites_luz_ajusta(l, a, st->adso.ia.p.flipX);
  motor.luzVisible = (st->adso.ia.p.objetos & LAMPARA) != 0;
}

static void frame(void) {
  buscador.contadorAnimGuillermo = st->guillermo.contadorAnimacion;
  logica_abre_espejo(abadia_roms);
  logica_tiempo();
  logica_lectura_libro();
  marcador_scroll_momento();
  logica_acciones_momento();
  logica_camara();
  cambio_pantalla(0);
  logica_coger_dejar();
  puertas_comprueba(logica.personajes, NUM_PERSONAJES, logica.mascaraPuertas);
  guillermo_run(&st->guillermo);
  adso_frame(&st->adso);
  ia_run(&st->malaquias.ia);
  ia_run(&st->abad.ia);
  ia_run(&st->berengario.ia);
  ia_run(&st->severino.ia);
  if (st->jorge.estaActivo) ia_run(&st->jorge.ia);
  if (st->bernardo.estaEnLaAbadia) ia_run(&st->bernardo.ia);
  buscador.generadoCamino = 0;
  luz();
  logica_reflejo(&st->spr[SPR_REFLEJOS], &st->spr[SPR_REFLEJOS + 1]);
#ifdef ABADIA47_SIM
  {                                                   /* the simulator only: ABADIA47_TRACE=1 prints the characters */
    extern char *getenv(const char *); extern int fprintf(void *, const char *, ...); extern void *stderr;
    static int n;
    if (getenv("ABADIA47_TRACE") && (n++ % 10) == 0) {
      fprintf(stderr, "luz %d ", motor.pantallaIluminada);
      fprintf(stderr, "dia %d hora %d pant %02x min %02x,%02x espejo %d fracaso %d bloque %x |", logica.dia, logica.momentoDia,
              motor.numPantalla, motor.rejilla.minPosX, motor.rejilla.minPosY, logica.espejoCerrado, logica.haFracasado,
              logica.despBloqueEspejo);
      for (int i = 0; i < NUM_PERSONAJES; i++) {
        Personaje *p = logica.personajes[i];
        fprintf(stderr, " %02x,%02x,%02x e%02x", p->e.posX, p->e.posY, p->e.altura, p->estado & 0xff);
        if (i) fprintf(stderr, " v%d/%d", ((PersonajeIA *)p)->aDondeVa, ((PersonajeIA *)p)->aDondeHaLlegado);
      }
      fprintf(stderr, "\n");
    }
  }
#endif
  motor_dibuja_pantalla();
  motor_dibuja_sprites();
  frases_procesa();
  if (st->guillermo.contadorAnimacion == 1) plat_sound(SFX_PASOS);
}

int logica_porcentaje(void);

/* the end of the investigation (VIGASOCO muestraPantallaFinInvestigacion): once Guillermo has failed and the
   phrase is said, the percentage solved, and a key to start again. The wording is this port's own. */
static int fin_investigacion(void) {
  if (!logica.haFracasado) return 0;
  logica.numPersonajeCamara = 0x80;
  if (frases_mostrando()) return 0;
  for (int j = 0; j < 160; j++) for (int i = 0; i < CPC_W; i++) cpc_mode1(i, j, 0);
  int porc = logica_porcentaje();
  char b[24];
  b[0] = (char)('0' + (porc / 10) % 10); b[1] = (char)('0' + porc % 10); b[2] = 0;
  marcador_imprime("RESULTADO", 120, 40, 3, 0);
  marcador_imprime(b, 152, 60, 3, 0);
  marcador_imprime("POR CIENTO", 116, 80, 3, 0);
  marcador_imprime("ENTER: OTRA VEZ", 96, 128, 3, 0);
  for (;;) {                                           /* a key down, then up */
    plat_input_update();
    if (plat_held(IN_QUIT)) return JUEGO_SALIR;
    if (plat_held(IN_BUTTON1) || plat_held(IN_SPACE)) break;
    if (plat_sleep(20)) return JUEGO_SALIR;
  }
  do { plat_input_update(); if (plat_sleep(20)) return JUEGO_SALIR; } while (plat_held(IN_BUTTON1) || plat_held(IN_SPACE));
  return JUEGO_OTRA;
}

/* the whole screen drawn again: the scoreboard, the room (at the start and after loading a game) */
static void redibuja(void) {
  for (int j = 0; j < CPC_H; j++) for (int i = 0; i < CPC_W; i++) cpc_mode1(i, j, 0);
  marcador_dibuja();
  marcador_muestra_dia();
  marcador_dibuja_objetos(st->guillermo.objetos, 0xff);
  marcador_decrementa_obsequium(0);
  motor.posXPantalla = motor.posYPantalla = -1;
  cambio_pantalla(1);
}

void juego_tras_cargar(void) {
  frases_init();
  marcador_reinicia_hora();
  redibuja();
}

int juego_partida(void) {
  redibuja();
#ifdef ABADIA47_SIM
  { extern char *getenv(const char *); if (getenv("ABADIA47_FAIL")) { logica.haFracasado = 1; logica.bonus = 0x0011; } }
#endif
  uint32_t inicio = plat_ms();
  for (;;) {
    plat_input_update();
    if (plat_pressed(IN_QUIT) || plat_pressed(IN_MENU)) {   /* EXIT or F1: the menu (save, load, settings, quit) */
      int m = plat_menu();
      if (m == PLAT_SALIR) { plat_music(-1); return JUEGO_SALIR; }
      plat_input_update();
      inicio = plat_ms();
      continue;
    }
    if (plat_pressed(IN_ZOOM)) plat_zoom();
    if (logica.investigacionCompleta && !frases_mostrando()) return JUEGO_FINAL;
    int f = fin_investigacion();
    if (f) return f;
    frame();
    int espera = plat_frame_ms() - (int)(plat_ms() - inicio);      /* a frame every 120 ms, as the CPC's */
    if (plat_sleep(espera > 0 ? espera : 0)) return JUEGO_SALIR;
    inicio = plat_ms();
  }
}

int juego_paseo(void) { return juego_partida(); }

void juego_free(void) { sprites_free(); gen_free(); buscador_free(); monjes_free(); free(st); st = NULL; }
