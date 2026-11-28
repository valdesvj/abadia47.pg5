/*
 * ABADIA47 - the game's logic. See logica.h.
 * C translation of VIGASOCO's Abadia driver (Logica.cpp, AccionesDia.cpp) by Manuel Abadia, (c) 2003-2005 the
 * VIGASOCO Project Team - VIGASOCO's licence (LICENSE), credits in NOTICE. Left out, as VIGASOCO marks them: its
 * cheat keys (1-7) to follow a monk, and its information mode.
 */
#include <string.h>
#include "cpc.h"
#include "plat.h"
#include "buscador.h"
#include "entidades.h"
#include "logica.h"
#include "marcador.h"
#include "monjes.h"

Logica logica;
extern uint8_t *abadia_roms;                         /* juego.c */
#define roms abadia_roms

#define guillermo  (personajes[GUILLERMO])
#define adso       (personajes[ADSO])
#define malaquias  (personajes[MALAQUIAS])
#define abad       (personajes[ABAD])
#define berengario (personajes[BERENGARIO])
#define severino   (personajes[SEVERINO])
#define jorge      (personajes[JORGE])
#define bernardo   (personajes[BERNARDO])

/* ------------------------------------------------------------------ a new game */
static void inicia_personajes(void) {
  for (int i = 0; i < NUM_PERSONAJES; i++) {
    Personaje *p = personajes[i];
    p->contadorAnimacion = 0; p->e.orientacion = DERECHA;
    p->bajando = 0; p->giradoEnDesnivel = 0; p->enDesnivel = 0;
    p->contadorObjetos = 0;
    if (i == GUILLERMO) continue;
    p->numBitAcciones = 0; p->pensarNuevoMovimiento = 0; p->posAcciones = 0;
    p->bufAcciones[0] = 0x10;                        /* think a new move */
    p->objetos = 0;
  }
  Personaje *g = guillermo;
  g->objetos = GAFAS;
  g->mascaraObjetos = LIBRO | GUANTES | GAFAS | PERGAMINO | LLAVE1 | LLAVE2;
  g->permisosPuertas = 0x08;
  g->e.posX = 0x88; g->e.posY = 0xa8; g->e.altura = 0;
  g->estado = 0; g->incrPosY = 2;

  adso->valorPosicion = 0x20;
  adso->mascaraObjetos = LLAVE3 | LAMPARA;
  adso->permisosPuertas = 0x08;
  adso->e.posX = g->e.posX - 2; adso->e.posY = g->e.posY + 2; adso->e.altura = g->e.altura;
  adso->estado = 0; adso->aDondeHaLlegado = -1;
  adso->oldEstado = 0; adso->movimientosFrustados = 0; adso->cntParaDormir = 0;

  Personaje *p = malaquias;
  p->e.posX = 0x26; p->e.posY = 0x26; p->e.altura = 0x0f;
  p->mascaraObjetos = LLAVE3 | LAMPARA; p->permisosPuertas = 0x1f;
  p->estado = 0; p->aDondeHaLlegado = -6; p->estado2 = 0; p->estaMuerto = 0;

  p = abad;
  p->e.posX = 0x88; p->e.posY = 0x84; p->e.altura = 0x02;
  p->mascaraObjetos = PERGAMINO; p->permisosPuertas = 0x19; p->puedeQuitarObjetos = 1;
  p->estado = 0; p->aDondeHaLlegado = -6;
  p->guillermoHaCogidoElPergamino = 0; p->contador = 0; p->numFrase = 0;

  p = berengario;
  p->e.posX = 0x28; p->e.posY = 0x48; p->e.altura = 0x0f;
  p->mascaraObjetos = 0; p->permisosPuertas = 0x1f;
  berengario_capucha(p, 0);
  p->estado = 0; p->aDondeHaLlegado = -6; p->estado2 = 0; p->estaVivo = 1; p->contadorPergamino = 0;

  p = severino;
  p->e.posX = 0xc8; p->e.posY = 0x28; p->e.altura = 0;
  p->mascaraObjetos = 0; p->permisosPuertas = 0x0c;
  p->estado = 0; p->aDondeHaLlegado = -6; p->estaVivo = 1;

  p = jorge;
  p->e.posX = 0; p->e.posY = 0; p->e.altura = 0;
  p->mascaraObjetos = 0; p->permisosPuertas = 0x1f;
  p->estado = 0; p->aDondeHaLlegado = -6; p->estaActivo = 0; p->contadorHuida = 0;

  p = bernardo;
  p->e.posX = 0; p->e.posY = 0; p->e.altura = 0;
  p->mascaraObjetos = 0; p->permisosPuertas = 0x1f; p->puedeQuitarObjetos = 1;
  p->estado = 0; p->aDondeHaLlegado = -6; p->estaEnLaAbadia = 0;
}

/* where the mirror room's heights end and its mirror block is (and the mirror shown shut) */
void logica_desp_habitacion_espejo(void) {
  int d = 0x18000 + 0x1056;
  while (roms[d] != 0xff && d < 0x1c000) d += (roms[d] & 0x08) ? 5 : 4;
  logica.despDatosAlturaEspejo = d;
  d = 0x1c000;
  for (int i = 0; i < 0x72; i++) d += roms[d];
  logica.despBloqueEspejo = 0;
  for (int i = 0; i < 0x100; i++, d++)
    if (roms[d] == 0x1f && roms[d + 1] == 0xaa && roms[d + 2] == 0x51) {
      d += 2;
      roms[d] = 0x11;
      logica.despBloqueEspejo = d;
      break;
    }
}

static void inicia_habitacion_espejo(void) {
  static const uint8_t alturas[5] = { 0xf5, 0x20, 0x62, 0x0b, 0xff };
  logica.espejoCerrado = 1;
  logica.numeroRomano = 0;
  memcpy(roms + logica.despDatosAlturaEspejo, alturas, 5);
  if (logica.despBloqueEspejo) {
    roms[logica.despBloqueEspejo] = 0x11;             /* the mirror shut */
    roms[logica.despBloqueEspejo - 2] = 0x1f;         /* the trap shut */
  }
}

void logica_inicia(void) {
  for (int i = 0; i < motor.numSprites; i++) motor.sprites[i]->esVisible = 0;
  inicia_personajes();
  ent_init(personajes[0]->e.sprite + SPR_PUERTAS, personajes[0]->e.sprite + SPR_OBJETOS, guillermo);
  inicia_habitacion_espejo();
  logica.dia = 1; logica.momentoDia = NONA;
  logica.duracionMomentoDia = 0; logica.oldMomentoDia = 0; logica.avanzarMomentoDia = 0;
  logica.obsequium = 31;
  logica.haFracasado = 0; logica.investigacionCompleta = 0; logica.bonus = 0;
  logica.mascaraPuertas = 0xef;
  logica.seAcabaLaNoche = 0; logica.haAmanecido = 0;
  logica.usandoLampara = 0; logica.lamparaDesaparecida = 1;
  logica.tiempoUsoLampara = 0; logica.cambioEstadoLampara = 0; logica.cntTiempoAOscuras = 0;
  logica.cntLeeLibroSinGuantes = 0; logica.pergaminoGuardado = 0;
  logica.hayMovimiento = 0; logica.cntMovimiento = 0;
  logica.numPersonajeCamara = 0; logica.opcionPersonajeCamara = 0;
  motor_personaje = guillermo;
  buscador_reinicia();
  frases_inicia();
}

/* ------------------------------------------------------------------ the book */
void logica_comprueba_lectura_libro(void) {
  if (!(guillermo->objetos & LIBRO) || (guillermo->objetos & GUANTES)) return;
  if ((++logica.cntLeeLibroSinGuantes & 0xff) == 0) {           /* the poison */
    guillermo->estado = guillermo->e.sprite->posYPant / 2;
    guillermo->incrPosY = -2;
    logica.haFracasado = 1;
    frases_muestra(0x22);                                         /* you are dead */
  }
}

/* ------------------------------------------------------------------ the bonuses and the camera */
static void actualiza_bonus_y_camara(void) {
  if ((berengario->aDondeVa == POS_LIBRO && berengario->e.posX < 0x50 && berengario->estaVivo) ||
      berengario->aDondeVa == POS_ABAD) { logica.opcionPersonajeCamara = BERENGARIO; return; }
  if (bernardo->aDondeVa == POS_ABAD) { logica.opcionPersonajeCamara = BERNARDO; return; }
  if ((logica.momentoDia == SEXTA && abad->aDondeHaLlegado >= 2) || abad->estado == 0x15 ||
      abad->guillermoHaCogidoElPergamino || abad->estado == 0x0b) { logica.opcionPersonajeCamara = ABAD; return; }
  if (malaquias->aDondeVa == POS_ABAD || (logica.momentoDia == VISPERAS && malaquias->estado < 6)) {
    logica.opcionPersonajeCamara = MALAQUIAS; return;
  }
  if (severino->aDondeVa == POS_GUILLERMO) { logica.opcionPersonajeCamara = SEVERINO; return; }
  logica.opcionPersonajeCamara = GUILLERMO;
  logica.bonus |= (guillermo->objetos & (GUANTES | LLAVE1 | LLAVE2)) | (adso->objetos & LLAVE3);
  if ((guillermo->objetos & PERGAMINO) == PERGAMINO) {
    if (logica.dia == 3 && logica.momentoDia == NOCHE) logica.bonus |= 0x1000;
    if ((guillermo->objetos & GAFAS) == GAFAS) logica.bonus |= 0x0100;
    if (motor.numPantalla == 0x0d && logica.numPersonajeCamara == 0) logica.bonus |= 0x2000;
  }
  if (logica.momentoDia == NOCHE && guillermo->e.posX < 0x60) logica.bonus |= 0x0001;
  if (guillermo->e.altura >= 0x16) {
    if ((guillermo->objetos & GAFAS) == GAFAS) logica.bonus |= 0x0080;
    if ((adso->objetos & LAMPARA) == LAMPARA) logica.bonus |= 0x0020;
    logica.bonus |= 0x0010;
  }
  if (motor.numPantalla == 0x72) logica.bonus |= 0x0200;
}

void logica_comprueba_bonus_y_camara(void) {
  actualiza_bonus_y_camara();
  int tecla = 0;
  if ((guillermo->objetos & GUANTES) == GUANTES && (jorge->estado == 0x0d || jorge->estado == 0x0e || jorge->estado == 0x0f)) {
    logica.cntMovimiento = 0x32;
    logica.opcionPersonajeCamara = JORGE;
  } else if (plat_held(IN_UP) || plat_held(IN_LEFT) || plat_held(IN_RIGHT)) tecla = 1;
  if (!tecla) {
    if (++logica.cntMovimiento < 0x32) goto fija;
    if (logica.numPersonajeCamara != logica.opcionPersonajeCamara) {
      logica.numPersonajeCamara = logica.opcionPersonajeCamara;
      logica.cntMovimiento = logica.opcionPersonajeCamara;
    }
  } else { logica.numPersonajeCamara = 0; logica.cntMovimiento = 0; }
fija:
  motor_personaje = personajes[logica.numPersonajeCamara & 0x7f];
}

/* ------------------------------------------------------------------ time */
void logica_ejecuta_acciones_momento_dia(void) {
  frases_actualiza_estado();
  if (motor_personaje->contadorAnimacion & 1) return;
  if (!logica.avanzarMomentoDia) { acciones_dia_ejecuta(); return; }
  if (mostrandoFrase) return;
  logica.avanzarMomentoDia = 0;
  marcador_avanza_momento_dia();
  acciones_dia_ejecuta();
}

static void comprueba_fin_lampara(void) {
  if (!(adso->objetos & LAMPARA) || !logica.usandoLampara || motor.pantallaIluminada) return;
  logica.tiempoUsoLampara++;
  if ((logica.tiempoUsoLampara & 0xff) || logica.cambioEstadoLampara) return;
  int t = (logica.tiempoUsoLampara >> 8) & 0xff;
  if (t == 3) logica.cambioEstadoLampara = 1;          /* running out */
  else if (t == 6) logica.cambioEstadoLampara = 2;     /* out */
}

static void comprueba_fin_noche(void) {
  logica.seAcabaLaNoche = 0;
  if (!logica.duracionMomentoDia) return;
  if ((logica.duracionMomentoDia & 0xff) == 0 && logica.momentoDia == NOCHE) {
    int t = (logica.duracionMomentoDia >> 8) & 0xff;
    if (t == 2) logica.seAcabaLaNoche = 1;
    else if (t == 0) logica.haAmanecido = 1;
  }
}

void logica_actualiza_variables_tiempo(void) {
  if (logica.duracionMomentoDia && --logica.duracionMomentoDia == 0) marcador_avanza_momento_dia();
  comprueba_fin_lampara();
  comprueba_fin_noche();
}

int logica_porcentaje_mision(void) {
  if (logica.investigacionCompleta) return -1;        /* the end: the last manuscript */
  int p = 7 * (logica.dia - 1) + logica.momentoDia;
  for (int i = 0; i < 16; i++) if (logica.bonus & (1 << i)) p += 4;
  return p < 5 ? 0 : p;
}

void logica_reinicia_contadores_lampara(void) {
  if (!(malaquias->objetos & LAMPARA) && logica.tiempoUsoLampara == 0) return;
  logica.tiempoUsoLampara = 0;
  logica.usandoLampara = 0;
  adso->objetos &= ~LAMPARA;
  malaquias->objetos &= ~LAMPARA;
  logica.lamparaDesaparecida = 1;
  acciones_coloca_objeto(7, 0, 0, 0);
}

/* ------------------------------------------------------------------ the mirror */
static int refleja(Personaje *p, Sprite *s) {
  Rejilla *r = &motor.rejilla;
  if (r->minPosX != 0x1c || r->minPosY != 0x5c) return 0;
  if (motor_altura_base_planta(p->e.altura) != 0x16) return 0;
  if (p->e.altura - motor_altura_base_planta(p->e.altura) >= 8) return 0;
  int x = p->e.posX - 0x20, y = p->e.posY - 0x62;
  if (x < 0 || x >= 10 || y < 0 || y >= 10) return 0;
  int ori = p->e.orientacion, cnt = p->contadorAnimacion, oldX = p->e.posX;
  p->contadorAnimacion = cnt ^ 2;
  p->e.posX = 0x21 - (oldX - 0x21);
  if (!(ori & 1)) p->e.orientacion = ori ^ 2;
  if (p->enDesnivel) p->e.posX--;
  s->oldPosXPant = s->posXPant; s->oldPosYPant = s->posYPant;
  s->oldAlto = s->alto; s->oldAncho = s->ancho;
  Sprite *t = p->e.sprite;
  int flip = p->flipX;
  p->e.sprite = s;
  pers_actualiza_sprite(p);
  p->e.sprite = t;
  p->flipX = flip;
  p->e.orientacion = ori; p->contadorAnimacion = cnt; p->e.posX = oldX;
  return 1;
}

void logica_reflejo_espejo(void) {
  Sprite *s = motor.sprites[SPR_REFLEJOS];
  if (logica.espejoCerrado) {
    if (!refleja(guillermo, s)) s->esVisible = 0;
    if (!refleja(adso, s + 1)) s[1].esVisible = 0;
  } else { s->esVisible = 0; s[1].esVisible = 0; }
}

static int pulsado_qr(void) {
  if (guillermo->e.posX != 0x22 || guillermo->e.altura != 0x1a) return 0;
  if (!plat_held(IN_Q) || !plat_held(IN_R)) return 0;
  switch (guillermo->e.posY) {
  case 0x6d: return 1;                                /* the left stair */
  case 0x69: return 2;                                /* the middle one */
  case 0x65: return 3;                                /* the right one */
  default: return 0;
  }
}

void logica_comprueba_abre_espejo(void) {
  if (!logica.espejoCerrado) return;
  int qr = pulsado_qr();
  if (!qr) return;
  logica.bonus |= 0x0400;
  if (qr == logica.numeroRomano) {
    roms[logica.despDatosAlturaEspejo] = 0xff;        /* Guillermo can go through */
    if (logica.despBloqueEspejo) roms[logica.despBloqueEspejo] = 0x51;   /* the mirror open */
  } else {
    guillermo->estado = 0x14;                         /* the trap */
    logica.haFracasado = 1;
    if (logica.despBloqueEspejo) roms[logica.despBloqueEspejo - 2] = 0x6b;
    frases_muestra(0x22);                             /* you are dead */
  }
  motor.posXPantalla = motor.posYPantalla = -1;
  logica.espejoCerrado = 0;
  plat_sound(SND_ESPEJO);
}

/* the Roman numeral of the mirror's riddle, into the word the manuscript's phrase uses (word 6 of the table) */
static void pon_numero_romano(void) {
  static const char numeros[3][3] = { { 'I', 'X', 'X' }, { 'X', 'I', 'X' }, { 'X', 'X', 'I' } };
  int w = 0xb580;
  for (int i = 0; i < 6; i++) { while (!(roms[w] & 0x80) && w < 0xbb00) w++; w++; }
  if (!(roms[w] & 0x80) && !(roms[w + 1] & 0x80) && (roms[w + 2] & 0x80))   /* a word of 3 letters */
    for (int i = 0; i < 3; i++) roms[w + i] = (uint8_t)(numeros[logica.numeroRomano - 1][i] | (i == 2 ? 0x80 : 0));
}

void logica_genera_numero_romano(void) {
  if (logica.numeroRomano == 0) {
    logica.numeroRomano = (int)(plat_ms() & 3);
    if (logica.numeroRomano == 0) logica.numeroRomano = 1;
    pon_numero_romano();
  }
  frases_muestra(0x00);                               /* the manuscript's riddle */
}

/* after loading a game: the mirror room and the riddle's numeral as they were */
void logica_restaura_roms(void) {
  if (logica.espejoCerrado) {
    int n = logica.numeroRomano;
    inicia_habitacion_espejo();
    logica.numeroRomano = n;
  } else {
    roms[logica.despDatosAlturaEspejo] = 0xff;
    if (logica.despBloqueEspejo) roms[logica.despBloqueEspejo] = 0x51;
  }
  if (logica.numeroRomano >= 1 && logica.numeroRomano <= 3) pon_numero_romano();
}

/* ================================================================== AccionesDia */
void acciones_coloca_objeto(int n, int x, int y, int h) {
  Objeto *o = &objetos[n];
  o->seHaCogido = 0; o->seEstaCogiendo = 0; o->personaje = 0;
  o->e.posX = x; o->e.posY = y; o->e.altura = h; o->e.orientacion = DERECHA;
}

void acciones_coloca_personaje(Personaje *p, int x, int y, int h, int ori) {
  p->e.posX = x; p->e.posY = y; p->e.altura = h; p->e.orientacion = ori;
  p->enDesnivel = 0; p->giradoEnDesnivel = 0; p->bajando = 0;
}

static void bloque(int x, int y, int ink) {
  for (int i = 0; i < 4; i++) { cpc_mode1(32 + x * 4 + i, y, ink); cpc_mode1(32 + x * 4 + i, y + 1, ink); }
}

static void espiral(int color) {
  int x = 0, y = 0, der = 0x3f, abajo = 0x4f, izq = 0x3f, arriba = 0x4e, c = 0, retardo = 4;
  for (int i = 0; i < 32; i++) {
    int n = der; der -= i == 0 ? 1 : 2;
    for (int j = 0; j < n; j++) bloque(x++, y, c);
    plat_sleep(retardo);
    n = abajo; abajo -= 2;
    for (int j = 0; j < n; j++) { bloque(x, y, c); y += 2; }
    plat_sleep(retardo);
    n = izq; izq -= 2;
    for (int j = 0; j < n; j++) bloque(x--, y, c);
    plat_sleep(retardo);
    n = arriba; arriba -= 2;
    for (int j = 0; j < n; j++) { bloque(x, y, c); y -= 2; }
    plat_sleep(retardo);
    c ^= color;
    if (i && (i % 8) == 0) retardo--;
  }
  bloque(x, y, c);
}

void acciones_efecto_espiral(void) {
  espiral(3);
  espiral(0);
  motor.posXPantalla = motor.posYPantalla = -1;       /* the room is drawn again */
}

static void puertas_ala_izquierda_abiertas(void) {
  Puerta *p = &puertas[5];
  p->e.orientacion = IZQUIERDA; p->haciaDentro = 1; p->estaFija = 1; p->estaAbierta = 1;
  p = &puertas[6];
  p->e.orientacion = IZQUIERDA; p->haciaDentro = 0; p->estaFija = 1; p->estaAbierta = 1;
}

void acciones_dia_ejecuta(void) {
  if (logica.momentoDia == logica.oldMomentoDia) return;
  logica.oldMomentoDia = logica.momentoDia;
  logica.cntMovimiento = 0;
  switch (logica.momentoDia) {
  case NOCHE:
    if (logica.dia == 5) {
      acciones_coloca_objeto(2, 0x1b, 0x23, 0x18);    /* the glasses in the library's lit room */
      acciones_coloca_objeto(4, 0x89, 0x3e, 0x08);    /* key 1 on the altar */
    } else if (logica.dia == 6) {
      acciones_coloca_objeto(5, 0x35, 0x35, 0x13);    /* key 2 on Malaquias's table */
      acciones_coloca_personaje(jorge, 0x12, 0x65, 0x18, ARRIBA);   /* Jorge behind the mirror */
      jorge->estaActivo = 1;
    }
    break;
  case PRIMA:
    acciones_efecto_espiral();
    logica.mascaraPuertas = 0xef;
    cpc_set_palette(PAL_GAME[PAL_DAY], 4);
    puertas_ala_izquierda_abiertas();
    plat_sound(SND_CAMPANAS);
    if (logica.dia >= 3) {
      logica_reinicia_contadores_lampara();
      if (logica.lamparaDesaparecida) {
        logica.lamparaDesaparecida = 0;
        acciones_coloca_objeto(7, 0x5a, 0x2a, 0x04);  /* the lamp in the kitchen */
      }
    }
    if (logica.dia == 2) {                            /* the glasses go */
      guillermo->objetos &= 0xdf;
      berengario->objetos &= 0xdf;
      acciones_coloca_objeto(2, 0, 0, 0);
      marcador_dibuja_objetos(guillermo->objetos, 0xff);
    }
    if (logica.dia == 3) {                            /* Jorge hides the book */
      jorge->objetos = LIBRO;
      acciones_coloca_objeto(0, 0x0f, 0x2e, 0x00);
      jorge->numBitAcciones = 0; jorge->posAcciones = 0; jorge->bufAcciones[0] = 0x10;
      acciones_coloca_personaje(jorge, 0xc8, 0x24, 0x00, DERECHA);
      jorge->estaActivo = 1;
      abad->objetos = 0;
      if (!(guillermo->objetos & PERGAMINO)) {
        acciones_coloca_objeto(3, 0x18, 0x64, 0x18);  /* the manuscript behind the mirror */
        logica.pergaminoGuardado = 1;
      }
    }
    if (logica.dia == 5 && !(guillermo->objetos & LLAVE1)) acciones_coloca_objeto(4, 0, 0, 0);
    break;
  case TERCIA:
    acciones_efecto_espiral();
    plat_sound(SND_TINTINEO);
    break;
  case SEXTA:
    plat_sound(SND_CAMPANAS);
    if (logica.dia == 4) {                            /* Bernardo Gui comes */
      bernardo->estaEnLaAbadia = 1;
      acciones_coloca_personaje(bernardo, 0x88, 0x88, 0x02, DERECHA);
      bernardo->mascaraObjetos = PERGAMINO;
    }
    break;
  case NONA:
    acciones_efecto_espiral();
    if (logica.dia == 3) { jorge->estaActivo = 0; jorge->e.posX = jorge->e.posY = jorge->e.altura = 0; }
    plat_sound(SND_TINTINEO);
    break;
  case VISPERAS:
    plat_sound(SND_CAMPANAS);
    break;
  case COMPLETAS:
    acciones_efecto_espiral();
    cpc_set_palette(PAL_GAME[PAL_NIGHT], 4);
    logica.mascaraPuertas = 0xdf;
    plat_sound(SND_TINTINEO);
    break;
  }
}
