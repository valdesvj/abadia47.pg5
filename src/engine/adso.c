/*
 * ABADIA47 - Adso: follows Guillermo, makes way for him, reminds him of the hours, the lamp, sleep.
 * C translation of VIGASOCO's Abadia driver (Adso.cpp) by Manuel Abadia, (c) 2003-2005 the VIGASOCO Project Team -
 * VIGASOCO's licence (LICENSE), credits in NOTICE. His frames are the Amstrad's (0xa6ea-); his places are read
 * where the game keeps them (0x3d14, 3 bytes each: x, y, orientation << 6 | height).
 */
#include "plat.h"
#include "motor.h"
#include "ia.h"
#include "buscador.h"
#include "logica.h"
#include "personajes.h"

static const int oriMovimiento[8][4] = {
  { 3, 0, 2, 1 }, { 0, 3, 1, 2 }, { 1, 0, 2, 3 }, { 0, 1, 3, 2 },
  { 3, 2, 0, 1 }, { 2, 3, 1, 0 }, { 1, 2, 0, 3 }, { 2, 1, 3, 0 },
};
static const int despSegunOri[4][2] = { { +1, 0 }, { 0, -1 }, { -1, 0 }, { 0, +1 } };

const Fotograma ANIM_ADSO[8] = {
  { 0xa78a, 5, 0x20 }, { 0xa6ea, 5, 0x20 }, { 0xa78a, 5, 0x20 }, { 0xa82a, 5, 0x1f },
  { 0xa8c5, 4, 0x1e }, { 0xa93d, 4, 0x1e }, { 0xa8c5, 4, 0x1e }, { 0xa9b5, 4, 0x1e },
};

static Entidad lugares[3];

static void adso_piensa(PersonajeIA *c);

void adso_init(Adso *a, Sprite *s, uint8_t *roms) {
  ia_init(&a->ia, s, ANIM_ADSO, 8);
  a->ia.p.despY = -32;
  a->ia.mascarasPuertasBusqueda = 0x3c;
  lugares_lee(roms, 0x3d14, lugares, 3);
  a->ia.posiciones = lugares;
  a->ia.piensa = adso_piensa;
}

static void graba_comandos_avance(Adso *a, int ori) {
  Personaje *p = &a->ia.p;
  Entidad e = p->e;
  int en = p->enDesnivel, gi = p->giradoEnDesnivel, ba = p->bajando;
  ia_reinicia_buffer(&a->ia);
  if (p->e.orientacion != ori) { ia_modifica_orientacion(&a->ia, ori); p->e.orientacion = ori; }
  int d1 = 0, d2 = 0, ax = 0, ay = 0;
  rejilla_avance(&motor.rejilla, &p->e, p->enDesnivel, &d1, &d2, &ax, &ay);
  ia_avanza_posicion(&a->ia, d1, d2, ax, ay);
  ia_escribe(&a->ia, 0x1000, 12);
  ia_reinicia_buffer(&a->ia);
  p->bajando = ba; p->giradoEnDesnivel = gi; p->enDesnivel = en;
  p->e = e;
}

static void adso_run(Adso *a);

static void prueba_mover(Adso *a, int n) {
  Personaje *p = &a->ia.p;
  int x0, y0;
  if (!rejilla_central(&motor.rejilla, &p->e, &x0, &y0)) return;
  int base = motor.rejilla.bufAlturas[y0][x0] & 0x0f;
  Rejilla *tmp = buscador.rej;
  buscador.rej = &motor.rejilla;
  for (int i = 0; i < 3; i++) {
    int ori = oriMovimiento[n & 7][i];
    int x = x0 + despSegunOri[ori][0], y = y0 + despSegunOri[ori][1];
    if (x < 1 || y < 1 || x > 22 || y > 22) continue;
    motor.rejilla.bufAlturas[y][x] &= 0x7f;
    int h = motor.rejilla.bufAlturas[y][x];
    if (buscador_es_destino(x, y, h, base, 0)) {
      motor.rejilla.bufAlturas[y][x] &= 0x7f;
      graba_comandos_avance(a, ori);
      pers_marca(p, p->valorPosicion);
      buscador.rej = tmp;
      adso_run(a);
      return;
    }
  }
  pers_marca(p, p->valorPosicion);
  buscador.rej = tmp;
}

static void avanza_segun_guillermo(Adso *a) {
  pers_marca(&a->ia.p, 0);
  int n = logica.personajes[0]->e.orientacion + 1;
  if (n == 3) n = 7;
  prueba_mover(a, n);
}

static void libera_paso(Adso *a) {
  Personaje *g = logica.personajes[0], *p = &a->ia.p;
  pers_marca(p, 0);
  int n = 0, dx = p->e.posX - g->e.posX, dy = p->e.posY - g->e.posY;
  if (dx < 0) { dx = -dx; n |= 4; }
  if (dy < 0) { dy = -dy; n |= 2; }
  if (dy < dx) n++;
  prueba_mover(a, n);
}

static void adso_run(Adso *a) {
  static int profundidad;                             /* run() calls itself after writing a move */
  if (profundidad > 2) return;
  profundidad++;
  PersonajeIA *c = &a->ia;
  Personaje *p = &c->p, *g = logica.personajes[0];
  buscador.seBuscaRuta = 1;
  adso_piensa(c);
  logica.numeroAleatorio = c->bufAcciones[0];
  buscador_modifica_puertas(c->mascarasPuertasBusqueda);
  ia_mueve(c);
  if (c->aDondeVa != POS_GUILLERMO) { buscador_genera_acciones(c); profundidad--; return; }
  if (logica.numPersonajeCamara >= 2) { profundidad--; return; }
  if (!c->pensarNuevoMovimiento) {
    if (!logica.hayMovimiento && ++a->movimientosFrustados >= 10) {
      a->movimientosFrustados = 0;
      c->posAcciones = 0; c->numBitAcciones = 0; c->bufAcciones[0] = 0x10;
    }
    profundidad--;
    return;
  }
  int xr, yr;
  if (rejilla_central(&motor.rejilla, &p->e, &xr, &yr)) {
    if (plat_held(IN_UP)) {
      int d1 = 0, d2, ax, ay;
      rejilla_avance_ini(&motor.rejilla, &g->e, 0, g->enDesnivel, &d1, &d2, &ax, &ay);
      int aux = motor.rejilla.bufCalculoAvance[0][1] | motor.rejilla.bufCalculoAvance[0][2] |
                motor.rejilla.bufCalculoAvance[1][1] | motor.rejilla.bufCalculoAvance[1][2];
      if (aux & 0x20) { libera_paso(a); profundidad--; return; }
    }
    if (plat_held(IN_DOWN)) { avanza_segun_guillermo(a); profundidad--; return; }
    pers_marca(p, 0);
    pers_marca(g, 0);
    int xd, yd;
    rejilla_pos(&motor.rejilla, p->e.posX, p->e.posY, &xd, &yd);
    rejilla_pos(&motor.rejilla, g->e.posX, g->e.posY, &buscador.posXIni, &buscador.posYIni);
    Rejilla *tmp = buscador.rej;
    buscador.rej = &motor.rejilla;
    int ok = buscador_busca_en_pantalla(xd, yd);
    buscador_limpia_bits();
    buscador.rej = tmp;
    pers_marca(p, p->valorPosicion);
    pers_marca(g, g->valorPosicion);
    if (ok) {
      int n = 4;
      if (!p->enDesnivel) { n--; if (p->e.posX != g->e.posX && p->e.posY != g->e.posY) n++; }
      if (buscador.nivelRecursion >= n) { graba_comandos_avance(a, buscador.oriFinal); adso_run(a); }
    }
  } else {
    buscador.alternativaActual = 0;
    buscador.numAlternativas = 1;
    if (buscador_busca_camino(c, &g->e) == -1) adso_run(a);
  }
  profundidad--;
}

void adso_frame(Adso *a) { adso_run(a); }

static void escribe_sn(int muestra) { marcador_imprime(muestra ? "S:N" : "   ", 148, 164, 4, 0); }

static void adso_piensa(PersonajeIA *c) {
  Adso *a = (Adso *)c;
  Personaje *p = &c->p, *g = logica.personajes[0];
  int frase = 0;
  if (g->objetos & PERGAMINO) logica.pergaminoGuardado = 0;
  if (logica.seAcabaLaNoche) frases_muestra(0x27);
  if (logica.cambioEstadoLampara == 1) { logica.cambioEstadoLampara = 0; frases_muestra_ya(0x28); }
  else if (logica.cambioEstadoLampara == 2) {
    logica.cambioEstadoLampara = 0;
    logica.usandoLampara = 0;
    frases_muestra_ya(0x2a);
    logica.cntTiempoAOscuras = 0x32;
    gen_limpia_pantalla(0);
    logica_reinicia_lampara();
  }
  if (!logica.haFracasado) {
    if (logica.cntTiempoAOscuras >= 1) {
      if (g->e.altura < 0x18) { logica.cntTiempoAOscuras = 0; return; }
      if (--logica.cntTiempoAOscuras == 1) { logica.haFracasado = 1; frases_muestra_ya(0x2b); return; }
    } else if (p->e.altura >= 0x18) {                 /* the library */
      c->aDondeVa = POS_GUILLERMO;
      if (!(p->objetos & LAMPARA)) { frases_muestra_ya(0x13); logica.cntTiempoAOscuras = 0x64; return; }
      logica.usandoLampara = 1;
    } else { logica.usandoLampara = 0; logica.cntTiempoAOscuras = 0; }
  }
  switch (logica.momentoDia) {
  case SEXTA: c->aDondeVa = 1; a->oldEstado = 7; frase = 0x0c; break;
  case PRIMA: case VISPERAS: c->aDondeVa = 0; a->oldEstado = 1; frase = 0x0b; break;
  case COMPLETAS: p->estado = 6; c->aDondeVa = 2; return;
  case NOCHE:
    if (p->estado == 4) {                             /* asking whether to sleep: S or N */
      if (motor.numPantalla == 0x37) logica.avanzarMomentoDia = 1;
      if (!frases_mostrando()) {
        if (a->cntParaDormir >= 100) logica.avanzarMomentoDia = 1;
        else {
          a->cntParaDormir++;
          escribe_sn((a->cntParaDormir & 1) == 0);
          if (a->cntParaDormir & 1) {
            if (plat_held(IN_YES)) logica.avanzarMomentoDia = 1;
            if (plat_held(IN_NO)) p->estado = 5;
          }
        }
      }
      return;
    }
    c->aDondeVa = POS_GUILLERMO;
    if (p->estado == 5) { if (motor.numPantalla == 0x3e) return; p->estado = 6; }
    if (p->estado == 6) {
      if (ia_esta_cerca(c, g) && motor.numPantalla == 0x3e) { a->cntParaDormir = 0; p->estado = 4; frases_muestra(0x12); }
      return;
    }
    /* fall through */
  default: c->aDondeVa = POS_GUILLERMO; return;
  }
  if (p->estado != a->oldEstado) {
    if (ia_esta_cerca(c, g)) frases_muestra(frase);
    p->estado = a->oldEstado;
  }
}
