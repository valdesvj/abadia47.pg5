/*
 * ABADIA47 - the game's logic. See logica.h.
 * C translation of VIGASOCO's Abadia driver (Logica.cpp) by Manuel Abadia, (c) 2003-2005 the VIGASOCO Project Team -
 * VIGASOCO's licence (LICENSE), credits in NOTICE. The starting data are read where the game keeps them:
 *   0x3036  the characters' table (15 bytes each; x, y, height at +2, +3, +4)
 *   0x2dd9  the doors each may open      the places: adso.c, monjes.c
 */
#include <string.h>
#include "cpc.h"
#include "plat.h"
#include "motor.h"
#include "generador.h"
#include "entidades.h"
#include "buscador.h"
#include "personajes.h"
#include "marcador.h"
#include "musica.h"
#include "frases.h"
#include "logica.h"

Logica logica;
extern uint8_t *abadia_roms;

void lugares_lee(const uint8_t *roms, int dir, Entidad *l, int n) {
  for (int i = 0; i < n; i++, dir += 3) {
    l[i] = (Entidad){ 0 };
    l[i].posX = roms[dir];
    l[i].posY = roms[dir + 1];
    l[i].orientacion = roms[dir + 2] >> 6;
    l[i].altura = roms[dir + 2] & 0x3f;
  }
}

void gen_limpia_pantalla(int ink) {
  for (int j = 0; j < 160; j++) for (int i = 32; i < 32 + 256; i++) cpc_mode1(i, j, ink);
}

/* ------------------------------------------------------------------ start (Logica::inicia) */
void logica_inicia(uint8_t *roms) {
  Personaje **p = logica.personajes;
  for (int i = 0; i < NUM_PERSONAJES; i++) {
    if (!p[i]) continue;
    p[i]->contadorAnimacion = 0;
    p[i]->e.orientacion = DERECHA;
    p[i]->bajando = p[i]->giradoEnDesnivel = p[i]->enDesnivel = 0;
    p[i]->estado = 0;
    if (i) {
      PersonajeIA *c = (PersonajeIA *)p[i];
      c->numBitAcciones = 0; c->pensarNuevoMovimiento = 0; c->posAcciones = 0; c->bufAcciones[0] = 0x10;
      c->aDondeHaLlegado = -6;
    }
    p[i]->permisosPuertas = ent_permisos_iniciales(roms, i);
    if (i >= 2 && i < 6) {                             /* the monks' starting positions: the characters' table */
      const uint8_t *t = roms + 0x3036 + 15 * i;
      p[i]->e.posX = t[2]; p[i]->e.posY = t[3]; p[i]->e.altura = t[4];
    }
  }
  Personaje *g = p[0];
  g->objetos = GAFAS;
  g->mascaraObjetos = LIBRO | GUANTES | GAFAS | PERGAMINO | LLAVE1 | LLAVE2;
  g->e.posX = 0x88; g->e.posY = 0xa8; g->e.altura = 0;  /* placed by the game's code, as VIGASOCO */
  g->incrPosY = 2;
  if (p[1]) {
    p[1]->valorPosicion = 0x20;
    p[1]->mascaraObjetos = LLAVE3 | LAMPARA;
    p[1]->objetos = 0;
    p[1]->e.posX = g->e.posX - 2; p[1]->e.posY = g->e.posY + 2; p[1]->e.altura = g->e.altura;
    ((PersonajeIA *)p[1])->aDondeHaLlegado = -1;
  }
  if (p[2]) p[2]->mascaraObjetos = LLAVE3 | LAMPARA;
  if (p[3]) { p[3]->mascaraObjetos = PERGAMINO; p[3]->puedeQuitarObjetos = 1; }
  logica.dia = 1;
  logica.momentoDia = NONA;
  logica.duracionMomentoDia = 0;
  logica.avanzarMomentoDia = 0;
  logica.obsequium = 31;
  logica.haFracasado = logica.investigacionCompleta = 0;
  logica.bonus = 0;
  logica.mascaraPuertas = 0xef;
  logica.seAcabaLaNoche = logica.haAmanecido = logica.usandoLampara = 0;
  logica.lamparaDesaparecida = 1;
  logica.tiempoUsoLampara = logica.cambioEstadoLampara = logica.cntTiempoAOscuras = 0;
  logica.cntLeeLibroSinGuantes = 0;
  logica.pergaminoGuardado = 0;
  logica.hayMovimiento = 0;
  logica.cntMovimiento = 0;
  logica.numPersonajeCamara = logica.opcionPersonajeCamara = 0;
  logica.espejoCerrado = 1;
  logica.numeroRomano = 0;
  buscador.generadoCamino = 0;
}

/* ------------------------------------------------------------------ each frame */
void logica_lectura_libro(void) {
  Personaje *g = logica.personajes[0];
  if (!(g->objetos & LIBRO) || (g->objetos & GUANTES)) return;
  if ((++logica.cntLeeLibroSinGuantes & 0xff) == 0) {  /* the poisoned pages */
    g->estado = g->e.sprite->posYPant / 2;
    g->incrPosY = -2;
    logica.haFracasado = 1;
    frases_muestra(0x22);
  }
}

static void fin_momento_dia(void) {
  if (logica.duracionMomentoDia && --logica.duracionMomentoDia == 0) marcador_avanza_momento();
}

static void fin_lampara(void) {
  Personaje *a = logica.personajes[1];
  if (!a || !(a->objetos & LAMPARA) || !logica.usandoLampara || motor.pantallaIluminada) return;
  if ((++logica.tiempoUsoLampara & 0xff) || logica.cambioEstadoLampara) return;
  int h = (logica.tiempoUsoLampara >> 8) & 0xff;
  if (h == 3) logica.cambioEstadoLampara = 1;
  else if (h == 6) logica.cambioEstadoLampara = 2;
}

static void fin_noche(void) {
  logica.seAcabaLaNoche = 0;
  if (!logica.duracionMomentoDia) return;
  if (!(logica.duracionMomentoDia & 0xff) && logica.momentoDia == NOCHE) {
    int h = (logica.duracionMomentoDia >> 8) & 0xff;
    if (h == 2) logica.seAcabaLaNoche = 1;
    else if (h == 0) logica.haAmanecido = 1;
  }
}

void logica_tiempo(void) { fin_momento_dia(); fin_lampara(); fin_noche(); }

void acciones_ejecuta(void);                           /* acciones.c */

void logica_acciones_momento(void) {
  frases_actualiza_estado();
  Personaje *seguido = logica.personajes[logica.numPersonajeCamara & 7];
  if (seguido->contadorAnimacion & 1) return;
  if (!logica.avanzarMomentoDia) { acciones_ejecuta(); return; }
  if (frases_mostrando()) return;
  logica.avanzarMomentoDia = 0;
  marcador_avanza_momento();
  acciones_ejecuta();
}

void logica_reinicia_lampara(void) {
  Personaje *m = logica.personajes[2], *a = logica.personajes[1];
  if (!(m->objetos & LAMPARA) && logica.tiempoUsoLampara == 0) return;
  logica.tiempoUsoLampara = 0;
  logica.usandoLampara = 0;
  a->objetos &= ~LAMPARA;
  m->objetos &= ~LAMPARA;
  logica.lamparaDesaparecida = 1;
  Objeto *o = &objetos[7];
  o->seHaCogido = o->seEstaCogiendo = 0;
  o->personaje = 0;
  o->e.posX = o->e.posY = o->e.altura = 0;
  o->e.orientacion = DERECHA;
}

/* who the camera should follow, and the bonus (VIGASOCO actualizaBonusYCamara) */
static void bonus_y_camara(void) {
  Personaje *g = logica.personajes[0];
  PersonajeIA **m = (PersonajeIA **)logica.personajes;
  Berengario *be = (Berengario *)m[4];
  Abad *ab = (Abad *)m[3];
  Malaquias *ma = (Malaquias *)m[2];
  if ((be->ia.aDondeVa == POS_LIBRO && be->ia.p.e.posX < 0x50 && be->estaVivo) || be->ia.aDondeVa == POS_ABAD) { logica.opcionPersonajeCamara = 4; return; }
  if (m[7]->aDondeVa == POS_ABAD) { logica.opcionPersonajeCamara = 7; return; }
  if ((logica.momentoDia == SEXTA && ab->ia.aDondeHaLlegado >= 2) || ab->ia.p.estado == 0x15 || ab->guillermoHaCogidoElPergamino || ab->ia.p.estado == 0x0b) { logica.opcionPersonajeCamara = 3; return; }
  if (ma->ia.aDondeVa == POS_ABAD || (logica.momentoDia == VISPERAS && ma->ia.p.estado < 0x06)) { logica.opcionPersonajeCamara = 2; return; }
  if (m[5]->aDondeVa == POS_GUILLERMO) { logica.opcionPersonajeCamara = 5; return; }
  logica.opcionPersonajeCamara = 0;
  logica.bonus |= (g->objetos & (GUANTES | LLAVE1 | LLAVE2)) | (m[1]->p.objetos & LLAVE3);
  if (g->objetos & PERGAMINO) {
    if (logica.dia == 3 && logica.momentoDia == NOCHE) logica.bonus |= 0x1000;
    if (g->objetos & GAFAS) logica.bonus |= 0x0100;
    if (motor.numPantalla == 0x0d && logica.numPersonajeCamara == 0) logica.bonus |= 0x2000;
  }
  if (logica.momentoDia == NOCHE && g->e.posX < 0x60) logica.bonus |= 0x0001;
  if (g->e.altura >= 0x16) {
    if (g->objetos & GAFAS) logica.bonus |= 0x0080;
    if (m[1]->p.objetos & LAMPARA) logica.bonus |= 0x0020;
    logica.bonus |= 0x0010;
  }
  if (motor.numPantalla == 0x72) logica.bonus |= 0x0200;
}

/* the camera follows Guillermo, or the character something is happening to when he stands still */
void logica_camara(void) {
  int pulsada = 0;
  Personaje *jorge = logica.personajes[6];
  bonus_y_camara();
  if ((logica.personajes[0]->objetos & GUANTES) && jorge->estado >= 0x0d && jorge->estado <= 0x0f) {
    logica.cntMovimiento = 0x32;
    logica.opcionPersonajeCamara = 6;
  } else if (plat_held(IN_UP) || plat_held(IN_LEFT) || plat_held(IN_RIGHT)) pulsada = 1;
  if (pulsada) { logica.numPersonajeCamara = 0; logica.cntMovimiento = 0; return; }
  if (++logica.cntMovimiento < 0x32) return;
  if (logica.numPersonajeCamara != logica.opcionPersonajeCamara) {
    logica.numPersonajeCamara = logica.opcionPersonajeCamara;
    logica.cntMovimiento = logica.opcionPersonajeCamara;
  }
}

/* the mission's percentage (VIGASOCO calculaPorcentajeMision) */
int logica_porcentaje(void) {
  int p = (logica.dia - 1) * 7 + logica.momentoDia;  /* the caller shows the ending when investigacionCompleta */
  for (int i = 0; i < 16; i++) if (logica.bonus & (1 << i)) p += 4;
  if (p < 5) p = 0;
  return p;
}

/* ------------------------------------------------------------------ objects */
static void coger_objetos(void) {
  for (int i = 0; i < NUM_PERSONAJES; i++) {
    Personaje *p = logica.personajes[i];
    if (!p) continue;
    p->contadorObjetos--;
    if (p->contadorObjetos != -1) return;             /* as the game: stops at the first busy one */
    p->contadorObjetos++;
    int aCoger = (p->mascaraObjetos ^ p->objetos) & p->mascaraObjetos;
    int m = 1 << NUM_OBJETOS;
    for (int j = 0; j < NUM_OBJETOS; j++) {
      m >>= 1;
      if (!(aCoger & m)) continue;
      if (objeto_cogido_por(&objetos[j], p, m)) break;
    }
  }
}

/* the first object carried that can be left in front of the character (Personaje::puedeDejarObjeto); -1 none */
static int puede_dejar(Personaje *p, int *xo, int *yo, int *ho) {
  int m = 1 << NUM_OBJETOS;
  p->contadorObjetos--;
  if (p->contadorObjetos != -1) return -1;
  p->contadorObjetos++;
  for (int i = 0; i < NUM_OBJETOS; i++) {
    m >>= 1;
    if (!(p->objetos & m)) continue;
    *xo = p->e.posX + 2 * tablaDespOri[p->e.orientacion][0];
    *yo = p->e.posY + 2 * tablaDespOri[p->e.orientacion][1];
    *ho = p->e.altura;
    int base = motor_altura_base_planta(p->e.altura), rel = p->e.altura - base, aqui = 0;
    if (base == motor.rejilla.minAltura) {
      int x, y;
      if (rejilla_pos(&motor.rejilla, *xo, *yo, &x, &y)) {
        uint8_t (*b)[24] = motor.rejilla.bufAlturas;
        int h = b[y][x];
        if (h & 0xf0) return -1;
        h &= 0x0f;
        if (h >= 0x0d || h - rel >= 5) return -1;
        if (h != b[y][x - 1] || h != b[y - 1][x] || h != b[y - 1][x - 1]) return -1;
        *ho = motor.rejilla.minAltura + h;
        aqui = 1;
      }
    }
    if (!aqui) { *xo = p->e.posX; *yo = p->e.posY; *ho = p->e.altura; }
    return i;
  }
  return -1;
}

void logica_deja_objeto(Personaje *p) {
  int x, y, h, n = puede_dejar(p, &x, &y, &h);
  if (n != -1) objeto_deja(&objetos[n], p, 1 << (NUM_OBJETOS - 1 - n), x, y, h);
}

void logica_coger_dejar(void) {
  Personaje *g = logica.personajes[0], *a = logica.personajes[1];
  int og = g->objetos, oa = a ? a->objetos : 0;
  coger_objetos();
  if (plat_held(IN_BUTTON1)) logica_deja_objeto(g);
  g->permisosPuertas |= ((g->objetos & LLAVE1) >> 3) | (g->objetos & LLAVE2);
  if (a) a->permisosPuertas = (a->permisosPuertas & 0xef) | ((a->objetos & LLAVE3) << 3);
  int dif = g->objetos ^ og;
  if ((dif & (PERGAMINO | GAFAS)) && (g->objetos & (PERGAMINO | GAFAS)) == (PERGAMINO | GAFAS)) logica_numero_romano();
  if (og != g->objetos) {
    plat_sound(g->objetos > og ? SFX_COGER : SFX_DEJAR);
    marcador_dibuja_objetos(g->objetos, dif);
  }
  if (a && oa != a->objetos) plat_sound(SFX_COGER);
  for (int i = 0; i < NUM_OBJETOS; i++) objetos[i].seEstaCogiendo = 0;
}

/* the numeral into the game's word 6, as the original (also after loading a game) */
void logica_escribe_numero_romano(void) {
  static const char *tabla[3] = { "IXX", "XIX", "XXI" };
  if (logica.numeroRomano < 1 || logica.numeroRomano > 3) return;
  uint8_t *roms = abadia_roms;
  int w = 0xb580;
  for (int n = 0; n < 6; n++) { while (!(roms[w] & 0x80)) w++; w++; }
  for (int i = 0; i < 3; i++) roms[w + i] = (uint8_t)(tabla[logica.numeroRomano - 1][i] | (i == 2 ? 0x80 : 0));
}

/* the manuscript's numeral (Logica::generaNumeroRomano) */
void logica_numero_romano(void) {
  if (logica.numeroRomano == 0) {
    logica.numeroRomano = (int)(plat_ms() & 3);
    if (logica.numeroRomano == 0) logica.numeroRomano = 1;
    logica_escribe_numero_romano();
  }
  frases_muestra(0x00);
}

/* ------------------------------------------------------------------ the mirror */
/* where the mirror room's height data and its mirror block are, in the game's memory (despHabitacionEspejo);
   the block is changed to a closed mirror */
void logica_espejo_init(uint8_t *img) {
  int d = 0x18000 + 0x1056;
  while (img[d] != 0xff) d += (img[d] & 0x08) ? 5 : 4;
  logica.despDatosAlturaEspejo = d;
  d = 0x1c000;
  for (int i = 0; i < 0x72; i++) d += img[d];
  logica.despBloqueEspejo = 0;
  for (int i = 0; i < 0x100; i++, d++)
    if (img[d] == 0x1f && img[d + 1] == 0xaa && img[d + 2] == 0x51) { logica.despBloqueEspejo = d + 2; break; }
  static const uint8_t alturas[5] = { 0xf5, 0x20, 0x62, 0x0b, 0xff };   /* iniciaHabitacionEspejo */
  logica.espejoCerrado = 1;
  logica.numeroRomano = 0;
  for (int i = 0; i < 5; i++) img[logica.despDatosAlturaEspejo + i] = alturas[i];
  if (logica.despBloqueEspejo) { img[logica.despBloqueEspejo] = 0x11; img[logica.despBloqueEspejo - 2] = 0x1f; }
}

static int pulsado_qr(void) {
  Personaje *g = logica.personajes[0];
  if (g->e.posX != 0x22 || g->e.altura != 0x1a || !plat_held(IN_QR)) return 0;
  switch (g->e.posY) { case 0x6d: return 1; case 0x69: return 2; case 0x65: return 3; default: return 0; }
}

void logica_abre_espejo(uint8_t *img) {
  if (!logica.espejoCerrado) return;
  int qr = pulsado_qr();
  if (!qr) return;
  logica.bonus |= 0x0400;
  if (qr == logica.numeroRomano) {
    img[logica.despDatosAlturaEspejo] = 0xff;          /* Guillermo can go through */
    img[logica.despBloqueEspejo] = 0x51;               /* the mirror open */
  } else {
    logica.personajes[0]->estado = 0x14;               /* a trap opens and he falls */
    logica.haFracasado = 1;
    img[logica.despBloqueEspejo - 2] = 0x6b;
    frases_muestra(0x22);
  }
  motor.posXPantalla = motor.posYPantalla = -1;        /* the room is drawn again */
  logica.espejoCerrado = 0;
}

/* Guillermo and Adso in the mirror (realizaReflejoEspejo): their reflection goes in the sprite spr */
static int refleja(Personaje *p, Sprite *spr) {
  if (motor.rejilla.minPosX != 0x1c || motor.rejilla.minPosY != 0x5c) return 0;
  int base = motor_altura_base_planta(p->e.altura);
  if (base != 0x16 || p->e.altura - base >= 8) return 0;
  int x = p->e.posX - 0x20, y = p->e.posY - 0x62;
  if (x < 0 || x >= 10 || y < 0 || y >= 10) return 0;
  int ori = p->e.orientacion, anim = p->contadorAnimacion, oldX = p->e.posX;
  Sprite viejo = *spr;
  Sprite *propio = p->e.sprite;
  int hayMov = logica.hayMovimiento;
  *spr = *propio;                                      /* the same graphics as the character */
  spr->esVisible = viejo.esVisible; spr->posXPant = viejo.posXPant; spr->posYPant = viejo.posYPant;
  spr->ancho = viejo.ancho; spr->alto = viejo.alto;
  spr->oldPosXPant = viejo.posXPant; spr->oldPosYPant = viejo.posYPant;
  spr->oldAncho = viejo.ancho; spr->oldAlto = viejo.alto;
  p->contadorAnimacion = anim ^ 2;
  p->e.posX = 0x21 - (oldX - 0x21);
  if (!(ori & 1)) p->e.orientacion = ori ^ 2;
  if (p->enDesnivel) p->e.posX--;
  p->e.sprite = spr;
  pers_actualiza_sprite(p);
  p->e.sprite = propio;
  p->e.orientacion = ori; p->contadorAnimacion = anim; p->e.posX = oldX;
  logica.hayMovimiento = hayMov;
  return 1;
}

void logica_reflejo(Sprite *s0, Sprite *s1) {
  if (!logica.espejoCerrado || !refleja(logica.personajes[0], s0)) s0->esVisible = 0;
  if (!logica.espejoCerrado || !refleja(logica.personajes[1], s1)) s1->esVisible = 0;
}
