/*
 * ABADIA47 - what happens at each hour of the day: bells, doors, objects and characters put in place.
 * C translation of VIGASOCO's Abadia driver (AccionesDia.cpp) by Manuel Abadia, (c) 2003-2005 the VIGASOCO Project
 * Team - VIGASOCO's licence (LICENSE), credits in NOTICE.
 */
#include "cpc.h"
#include "plat.h"
#include "motor.h"
#include "entidades.h"
#include "personajes.h"
#include "marcador.h"
#include "musica.h"
#include "logica.h"

static void coloca_objeto(Objeto *o, int x, int y, int h) {
  o->seHaCogido = o->seEstaCogiendo = 0;
  o->personaje = 0;
  o->e.posX = x; o->e.posY = y; o->e.altura = h;
  o->e.orientacion = DERECHA;
}

static void coloca_personaje(Personaje *p, int x, int y, int h, int ori) {
  p->e.posX = x; p->e.posY = y; p->e.altura = h; p->e.orientacion = ori;
  p->enDesnivel = p->giradoEnDesnivel = p->bajando = 0;
}

/* the spiral that marks the hour (two passes: ink 3, then 0) */
static void bloque(int x, int y, int ink) {
  for (int i = 0; i < 4; i++) { cpc_mode1(32 + x * 4 + i, y, ink); cpc_mode1(32 + x * 4 + i, y + 1, ink); }
}

static void espiral(int color) {
  int x = 0, y = 0, der = 0x3f, aba = 0x4f, izq = 0x3f, arr = 0x4e, tinta = 0, retardo = 4;
  for (int i = 0; i < 32; i++) {
    int n = der; der -= (i == 0) ? 1 : 2;
    for (int j = 0; j < n; j++) bloque(x++, y, tinta);
    plat_sleep(retardo);
    n = aba; aba -= 2;
    for (int j = 0; j < n; j++) { bloque(x, y, tinta); y += 2; }
    plat_sleep(retardo);
    n = izq; izq -= 2;
    for (int j = 0; j < n; j++) bloque(x--, y, tinta);
    plat_sleep(retardo);
    n = arr; arr -= 2;
    for (int j = 0; j < n; j++) { bloque(x, y, tinta); y -= 2; }
    plat_sleep(retardo);
    tinta ^= color;
    if (i && (i % 8) == 0) retardo--;
  }
  bloque(x, y, tinta);
}

static void efecto_espiral(void) {
  espiral(3);
  espiral(0);
  motor.posXPantalla = motor.posYPantalla = -1;        /* the room is drawn again */
}

#define P(i) logica.personajes[i]

static void noche(void) {
  if (logica.dia == 5) {
    coloca_objeto(&objetos[2], 0x1b, 0x23, 0x18);
    coloca_objeto(&objetos[4], 0x89, 0x3e, 0x08);
  } else if (logica.dia == 6) {
    coloca_objeto(&objetos[5], 0x35, 0x35, 0x13);
    coloca_personaje(P(6), 0x12, 0x65, 0x18, ARRIBA);
    ((Jorge *)P(6))->estaActivo = 1;
  }
}

static void prima(void) {
  efecto_espiral();
  logica.mascaraPuertas = 0xef;
  cpc_set_palette(PAL_GAME[PAL_DAY], 4);
  for (int i = 5; i <= 6; i++) {
    puertas[i].e.orientacion = IZQUIERDA;
    puertas[i].haciaDentro = (i == 5);
    puertas[i].estaFija = puertas[i].estaAbierta = 1;
  }
  plat_sound(SFX_CAMPANAS);
  if (logica.dia >= 3) {
    logica_reinicia_lampara();
    if (logica.lamparaDesaparecida) { logica.lamparaDesaparecida = 0; coloca_objeto(&objetos[7], 0x5a, 0x2a, 0x04); }
  }
  if (logica.dia == 2) {                               /* Guillermo's spectacles disappear */
    P(0)->objetos &= 0xdf;
    P(4)->objetos &= 0xdf;
    coloca_objeto(&objetos[2], 0, 0, 0);
    marcador_dibuja_objetos(P(0)->objetos, 0xff);
  }
  if (logica.dia == 3) {
    Jorge *j = (Jorge *)P(6);
    P(6)->objetos = LIBRO;
    coloca_objeto(&objetos[0], 0x0f, 0x2e, 0x00);
    j->ia.numBitAcciones = 0; j->ia.posAcciones = 0; j->ia.bufAcciones[0] = 0x10;
    coloca_personaje(P(6), 0xc8, 0x24, 0x00, DERECHA);
    j->estaActivo = 1;
    P(3)->objetos = 0;
    if (!(P(0)->objetos & PERGAMINO)) { coloca_objeto(&objetos[3], 0x18, 0x64, 0x18); logica.pergaminoGuardado = 1; }
  }
  if (logica.dia == 5 && !(P(0)->objetos & LLAVE1)) coloca_objeto(&objetos[4], 0, 0, 0);
}

static void tercia(void) { efecto_espiral(); plat_sound(SFX_TINTINEO); }

static void sexta(void) {
  plat_sound(SFX_CAMPANAS);
  if (logica.dia == 4) {                               /* Bernardo Gui arrives */
    ((Bernardo *)P(7))->estaEnLaAbadia = 1;
    coloca_personaje(P(7), 0x88, 0x88, 0x02, DERECHA);
    P(7)->mascaraObjetos = PERGAMINO;
  }
}

static void nona(void) {
  efecto_espiral();
  if (logica.dia == 3) { ((Jorge *)P(6))->estaActivo = 0; P(6)->e.posX = P(6)->e.posY = P(6)->e.altura = 0; }
  plat_sound(SFX_TINTINEO);
}

static void visperas(void) { plat_sound(SFX_CAMPANAS); }

static void completas(void) {
  efecto_espiral();
  cpc_set_palette(PAL_GAME[PAL_NIGHT], 4);
  logica.mascaraPuertas = 0xdf;
  plat_sound(SFX_TINTINEO);
}

void acciones_ejecuta(void) {
  static void (*const acciones[7])(void) = { noche, prima, tercia, sexta, nona, visperas, completas };
  if (logica.momentoDia == logica.oldMomentoDia) return;
  logica.oldMomentoDia = logica.momentoDia;
  logica.cntMovimiento = 0;
  acciones[logica.momentoDia]();
}
