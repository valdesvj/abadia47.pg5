/*
 * ABADIA47 - Adso and the monks: what each one thinks, hour by hour, day by day.
 * C translation of VIGASOCO's Abadia driver (Adso.cpp, Malaquias.cpp, Abad.cpp, Berengario.cpp, Severino.cpp,
 * Jorge.cpp, Bernardo.cpp) by Manuel Abadia, (c) 2003-2005 the VIGASOCO Project Team - VIGASOCO's licence (LICENSE),
 * credits in NOTICE. The monks' faces: the driver's original CPC addresses in the game's memory.
 *
 * Each character's piensa() sets where it goes (aDondeVa: one of its places, or POS_GUILLERMO, POS_ABAD, ...) and
 * its state; the path finder takes it there. The phrases are numbers in the game's table (the comments say which
 * one, in short).
 */
#include "plat.h"
#include "personaje.h"
#include "buscador.h"
#include "entidades.h"
#include "logica.h"
#include "marcador.h"
#include "monjes.h"

#define guillermo  (personajes[GUILLERMO])
#define adso       (personajes[ADSO])
#define malaquias  (personajes[MALAQUIAS])
#define abad       (personajes[ABAD])
#define berengario (personajes[BERENGARIO])
#define severino   (personajes[SEVERINO])
#define jorge      (personajes[JORGE])
#define bernardo   (personajes[BERNARDO])

#define P(o, x, y, h) { o, x, y, h, 0 }

/* ================================================================== Adso */
static const Entidad posAdso[3] = {
  P(ABAJO, 0x84, 0x4e, 0x02),                          /* the church */
  P(ABAJO, 0x34, 0x39, 0x02),                          /* the refectory */
  P(ABAJO, 0xa8, 0x18, 0x00),                          /* his cell */
};
static const int oriMovimiento[8][4] = {
  { 3, 0, 2, 1 }, { 0, 3, 1, 2 }, { 1, 0, 2, 3 }, { 0, 1, 3, 2 },
  { 3, 2, 0, 1 }, { 2, 3, 1, 0 }, { 1, 2, 0, 3 }, { 2, 1, 3, 0 },
};
static const int despBufferSegunOri[4][2] = { { +1, 0 }, { 0, -1 }, { -1, 0 }, { 0, +1 } };

static void adso_run(Personaje *p);

static void escribe_sn(int muestra) { marcador_imprime(muestra ? "S:N" : "   ", 148, 164, 2, 3); }

/* states: 0 start, 1 to mass, 4 in his cell asking whether they sleep, 5 told no, 6 to his cell, 7 to eat */
static void adso_piensa(Personaje *p) {
  int numFrase = 0;
  if ((guillermo->objetos & PERGAMINO) == PERGAMINO) logica.pergaminoGuardado = 0;
  if (logica.seAcabaLaNoche) frases_muestra(0x27);                 /* dawn will break soon */
  if (logica.cambioEstadoLampara == 1) {
    logica.cambioEstadoLampara = 0;
    frases_muestra_ya(0x28);                                        /* the lamp is running out */
  } else if (logica.cambioEstadoLampara == 2) {
    logica.cambioEstadoLampara = 0;
    logica.usandoLampara = 0;
    frases_muestra_ya(0x2a);                                        /* the lamp has run out */
    logica.cntTiempoAOscuras = 0x32;
    marcador_rect(32, 0, 256, 160, 3);
    logica_reinicia_contadores_lampara();
  }
  if (!logica.haFracasado) {
    if (logica.cntTiempoAOscuras >= 1) {
      if (guillermo->e.altura < 0x18) { logica.cntTiempoAOscuras = 0; return; }
      logica.cntTiempoAOscuras--;
      if (logica.cntTiempoAOscuras == 1) {
        logica.haFracasado = 1;
        frases_muestra_ya(0x2b);                                    /* we'll never get out of here */
        return;
      }
    } else if (p->e.altura >= 0x18) {                               /* in the library */
      p->aDondeVa = POS_GUILLERMO;
      if ((p->objetos & LAMPARA) != LAMPARA) {
        frases_muestra_ya(0x13);                                    /* we must find a lamp */
        logica.cntTiempoAOscuras = 0x64;
        return;
      }
      logica.usandoLampara = 1;
    } else { logica.usandoLampara = 0; logica.cntTiempoAOscuras = 0; }
  }
  switch (logica.momentoDia) {
  case SEXTA: p->aDondeVa = 1; p->oldEstado = 7; numFrase = 0x0c; break;           /* to the refectory */
  case PRIMA: case VISPERAS: p->aDondeVa = 0; p->oldEstado = 1; numFrase = 0x0b; break;   /* to church */
  case COMPLETAS: p->estado = 6; p->aDondeVa = 2; return;
  case NOCHE:
    if (p->estado == 4) {                                           /* waiting: do we sleep? */
      if (motor.numPantalla == 0x37) logica.avanzarMomentoDia = 1;
      if (!mostrandoFrase) {
        if (p->cntParaDormir >= 100) logica.avanzarMomentoDia = 1;
        else {
          p->cntParaDormir++;
          escribe_sn((p->cntParaDormir & 1) == 0);
          if (p->cntParaDormir & 1) {
            if (plat_held(IN_SI)) logica.avanzarMomentoDia = 1;
            if (plat_held(IN_NO)) p->estado = 5;
          }
        }
      }
      return;
    }
    p->aDondeVa = POS_GUILLERMO;
    if (p->estado == 5) {
      if (motor.numPantalla == 0x3e) return;
      p->estado = 6;
    }
    if (p->estado == 6) {
      if (ia_esta_cerca(p, guillermo) && motor.numPantalla == 0x3e) {
        p->cntParaDormir = 0;
        p->estado = 4;
        frases_muestra(0x12);                                       /* shall we sleep? */
      }
      return;
    }
    /* fall through */
  default:
    p->aDondeVa = POS_GUILLERMO;
    return;
  }
  if (p->estado != p->oldEstado) {
    if (ia_esta_cerca(p, guillermo)) frases_muestra(numFrase);
    p->estado = p->oldEstado;
  }
}

static void graba_comandos_avance(Personaje *p, int ori) {
  Personaje o = *p;
  ia_reinicia_buffer(p);
  if (p->e.orientacion != ori) { ia_modifica_orientacion(p, ori); p->e.orientacion = ori; }
  int d1 = 0, d2 = 0, ax = 0, ay = 0;
  rejilla_avance(&motor.rejilla, &p->e, p->enDesnivel, -1, &d1, &d2, &ax, &ay);
  ia_avanza_posicion(p, d1, d2, ax, ay);
  ia_escribe_comandos(p, 0x1000, 12);
  ia_reinicia_buffer(p);
  p->bajando = o.bajando; p->giradoEnDesnivel = o.giradoEnDesnivel; p->enDesnivel = o.enDesnivel; p->e = o.e;
}

static void prueba_mover(Personaje *p, int n) {
  Rejilla *r = &motor.rejilla;
  int x0, y0;
  rejilla_central(r, &p->e, &x0, &y0);
  int base = r->bufAlturas[y0][x0] & 0x0f;
  Rejilla *antes = buscador.rejilla;
  buscador.rejilla = r;
  for (int i = 0; i < 3; i++) {
    int ori = oriMovimiento[n][i];
    int x = x0 + despBufferSegunOri[ori][0], y = y0 + despBufferSegunOri[ori][1];
    r->bufAlturas[y][x] &= 0x7f;
    if (buscador_es_posicion_destino(x, y, r->bufAlturas[y][x], base, 0)) {
      r->bufAlturas[y][x] &= 0x7f;
      graba_comandos_avance(p, ori);
      pers_marca(p, r, p->valorPosicion);
      buscador.rejilla = antes;
      adso_run(p);
      return;
    }
  }
  pers_marca(p, r, p->valorPosicion);
  buscador.rejilla = antes;
}

static void avanza_segun_guillermo(Personaje *p) {
  pers_marca(p, &motor.rejilla, 0);
  int n = guillermo->e.orientacion + 1;
  if (n == 3) n = 7;
  prueba_mover(p, n);
}

static void libera_paso_a_guillermo(Personaje *p) {
  pers_marca(p, &motor.rejilla, 0);
  int n = 0;
  int dx = p->e.posX - guillermo->e.posX;
  if (dx < 0) { dx = -dx; n |= 4; }
  int dy = p->e.posY - guillermo->e.posY;
  if (dy < 0) { dy = -dy; n |= 2; }
  if (dy < dx) n++;
  prueba_mover(p, n);
}

static int profundidad_adso;                           /* adso_run calls itself: never too deep */

static void adso_run(Personaje *p) {
  if (++profundidad_adso > 4) { profundidad_adso--; return; }
  buscador.seBuscaRuta = 1;
  adso_piensa(p);
  logica.numeroAleatorio = p->bufAcciones[0];
  buscador_modifica_puertas(p->mascarasPuertasBusqueda);
  pers_mueve(p);
  if (p->aDondeVa != POS_GUILLERMO) { buscador_genera_acciones(p); profundidad_adso--; return; }
  /* following Guillermo */
  if (logica.numPersonajeCamara >= 2) { profundidad_adso--; return; }
  if (!p->pensarNuevoMovimiento) {
    if (!logica.hayMovimiento && ++p->movimientosFrustados >= 10) {
      p->movimientosFrustados = 0;
      p->posAcciones = 0; p->numBitAcciones = 0; p->bufAcciones[0] = 0x10;
    }
    profundidad_adso--;
    return;
  }
  Rejilla *r = &motor.rejilla;
  int xr, yr;
  if (rejilla_central(r, &p->e, &xr, &yr)) {
    if (plat_held(IN_UP)) {                           /* in Guillermo's way: out of it */
      int d1 = 0, d2, ax, ay;
      rejilla_avance(r, &guillermo->e, guillermo->enDesnivel, 0, &d1, &d2, &ax, &ay);
      int aux = r->bufCalculoAvance[0][1] | r->bufCalculoAvance[0][2] | r->bufCalculoAvance[1][1] | r->bufCalculoAvance[1][2];
      if (aux & 0x20) { libera_paso_a_guillermo(p); profundidad_adso--; return; }
    }
    if (plat_held(IN_DOWN)) { avanza_segun_guillermo(p); profundidad_adso--; return; }
    pers_marca(p, r, 0);
    pers_marca(guillermo, r, 0);
    int xd = 0, yd = 0;
    rejilla_pos(r, p->e.posX, p->e.posY, &xd, &yd);
    rejilla_pos(r, guillermo->e.posX, guillermo->e.posY, &buscador.posXIni, &buscador.posYIni);
    Rejilla *antes = buscador.rejilla;
    buscador.rejilla = r;
    int ok = buscador_busca_en_pantalla(xd, yd);
    buscador_limpia_bits_en_pantalla();
    buscador.rejilla = antes;
    pers_marca(p, r, p->valorPosicion);
    pers_marca(guillermo, r, guillermo->valorPosicion);
    if (!ok) { profundidad_adso--; return; }
    int n = 4;
    if (!p->enDesnivel) {
      n--;
      if (p->e.posX != guillermo->e.posX && p->e.posY != guillermo->e.posY) n++;
    }
    if (buscador.nivelRecursion >= n) {               /* far from Guillermo: towards him */
      graba_comandos_avance(p, buscador.oriFinal);
      adso_run(p);
    }
  } else {
    buscador.alternativaActual = 0;
    buscador.numAlternativas = 1;
    if (buscador_busca_camino(p, &guillermo->e) == -1) adso_run(p);
  }
  profundidad_adso--;
}

/* ================================================================== Malaquias */
static const Entidad posMalaquias[9] = {
  P(ABAJO, 0x84, 0x48, 0x02),                          /* the church */
  P(ARRIBA, 0x2f, 0x37, 0x02),                         /* the refectory */
  P(ABAJO, 0x37, 0x38, 0x0f),                          /* his table, by the passage up to the library */
  P(IZQUIERDA, 0x3a, 0x34, 0x0f),                      /* barring the passage to the library */
  P(DERECHA, 0x5d, 0x77, 0x00),                        /* to shut the 2 doors of the left wing */
  P(DERECHA, 0x58, 0x2a, 0x00),                        /* the kitchen's table, before the passage */
  P(ABAJO, 0x35, 0x37, 0x13),                          /* where he leaves the key on his table */
  P(DERECHA, 0xbc, 0x18, 0x02),                        /* his cell */
  P(DERECHA, 0x68, 0x52, 0x00),                        /* Severino's cell */
};

/* states: 0 at his table, 2 took the key, 3 warned Guillermo, 4 to shut the left wing, 5 to the kitchen, 6 to
   church, 7 in church, 8 to his cell, 9 to prime, 0x0a to his table, 0x0b dying, 0x0c to fetch the abbot */
static void malaquias_piensa(Personaje *p) {
  if (p->estaMuerto == 2) { buscador.seBuscaRuta = 0; return; }
  if (p->estaMuerto == 1) {                           /* dying: he rises out of the picture */
    p->e.altura++;
    if (p->e.altura >= 0x14) { p->e.posX = p->e.posY = p->e.altura = 0; p->estaMuerto = 2; p->aDondeHaLlegado = 0; }
    buscador.seBuscaRuta = 0;
    return;
  }
  if (abad->estado == 0x0b) { buscador.seBuscaRuta = 0; return; }
  if (logica.momentoDia == NOCHE || logica.momentoDia == COMPLETAS) { p->aDondeVa = 7; p->estado = 8; return; }
  if (logica.momentoDia == VISPERAS) {
    if (p->estado == 0x0c) {
      p->aDondeVa = POS_ABAD;
      if (p->aDondeHaLlegado == POS_ABAD) { abad->estado = 0x0b; p->estado = 6; }
      return;
    }
    if (p->estado == 0) {
      p->mascaraObjetos = LLAVE3;
      p->aDondeVa = 6;
      if (p->aDondeHaLlegado == 6) p->estado = 2; else return;
    }
    if (p->estado < 4) {
      if (guillermo->e.altura >= 0x0c) p->aDondeVa = POS_GUILLERMO;
      else { p->estado = 4; return; }
      if (p->estado == 2) {
        if (ia_esta_cerca(p, guillermo)) {
          frases_muestra_ya(0x09);                     /* you must leave the building */
          p->estado = 3;
          p->contadorEnScriptorium = 0;
        }
        return;
      }
      if (p->estado == 3) {
        if (++p->contadorEnScriptorium >= 0xfa) { frases_muestra_ya(0x0a); p->estado = 0x0c; }   /* I'll warn the abbot */
        return;
      }
    }
    if (p->estado == 4) {
      p->aDondeVa = 4;
      if (p->aDondeHaLlegado == 4) {
        if ((berengario->estaVivo && berengario->e.posX < 0x62) || (bernardo->estaEnLaAbadia && bernardo->e.posX < 0x62))
          buscador.seBuscaRuta = 0;
        else { p->estado = 5; puertas[5].estaFija = 0; puertas[6].estaFija = 0; }
      }
      return;
    }
    if (p->estado == 5) {
      p->aDondeVa = 5;
      logica.mascaraPuertas = 0xdf;
      if (guillermo->e.posX < 0x60) p->estado = 0x0c;
      ia_si_ha_llegado_avanza_estado(p);
      return;
    }
    if (p->estado == 6) { p->aDondeVa = 0; ia_si_ha_llegado_avanza_estado(p); }
    if (p->estado == 0x0b) { if (!mostrandoFrase) p->estaMuerto = 1; return; }
    if (p->estado == 7) {
      if (logica.dia == 5 && motor.numPantalla == 0x22) {
        p->aDondeHaLlegado = 1;
        p->estado = 0x0b;
        frases_muestra_ya(0x1f);                       /* it was true, the power of a thousand scorpions */
      }
      return;
    }
    return;
  }
  if (logica.momentoDia == PRIMA) { p->estado = 9; p->aDondeVa = 0; return; }
  if (p->aDondeHaLlegado == 2) {                      /* at his table: he leaves the key */
    p->estado = 0;
    p->mascaraObjetos = 0;
    if ((p->objetos & LLAVE3) == LLAVE3) { p->objetos &= 0xfd; acciones_coloca_objeto(6, 0x35, 0x35, 0x13); }
  }
  if (p->estado == 0) {
    if (ia_esta_cerca(p, guillermo)) {
      if (p->aDondeVa == 3) {
        if (!(p->estado2 & 0x80)) {
          if (guillermo->e.posY < 0x38) { p->estado2 |= 0x80; frases_muestra_ya(0x33); }   /* you may not go up */
        } else if (!(p->estado2 & 0x40) && logica.dia == 2 && !mostrandoFrase) {
          p->estado2 |= 0x40;
          frases_muestra(0x34);                        /* Berengario will show you the scriptorium */
        }
        return;
      }
      ia_descartar_movimientos(p);
      if (!plat_held(IN_UP)) buscador.seBuscaRuta = 0;
      else p->aDondeVa = 3;                            /* he bars Guillermo's way */
    } else p->aDondeVa = 2;
    return;
  }
  if (logica.momentoDia == TERCIA) {
    if (p->estado == 9 && logica.dia == 5) {          /* the fifth day: Severino */
      p->aDondeVa = 8;
      if (p->aDondeHaLlegado == 8 && severino->aDondeHaLlegado == 2) {
        severino->estaVivo = 0;
        severino->e.posX = severino->e.posY = severino->e.altura = 0;
        p->estado = 0x0a;
      }
      return;
    }
    p->estado = 0x0a;
    p->aDondeVa = 2;
  }
}

static void malaquias_avanza(Personaje *p) {
  if (p->estaMuerto == 1) pers_actualiza_sprite(p);
  else pers_avanza_animacion_o_mueve(p);
}

/* ================================================================== the abbot */
static const Entidad posAbad[10] = {
  P(ARRIBA, 0x88, 0x3c, 0x04),                         /* the altar */
  P(IZQUIERDA, 0x3d, 0x37, 0x02),                      /* the refectory */
  P(DERECHA, 0x54, 0x3c, 0x02),                        /* his cell */
  P(ARRIBA, 0x88, 0x84, 0x02),                         /* the abbey's entrance */
  P(ABAJO, 0xa4, 0x58, 0x00),                          /* the first stop of the welcome */
  P(DERECHA, 0xa5, 0x21, 0x02),                        /* Guillermo's cell's door */
  P(DERECHA, 0x9c, 0x2a, 0x02),                        /* the monks' door to the church */
  P(DERECHA, 0xc7, 0x27, 0x00),                        /* where he introduces Jorge */
  P(ABAJO, 0x68, 0x61, 0x02),                          /* Severino's cell's door */
  P(DERECHA, 0x3a, 0x34, 0x0f),                        /* the passage up to the library */
};
static const int monjesIglesiaEnPrima[7] = { 0, 0x36, 0x26, 0x26, 0xa6, 0x02, 0x02 };
static const int frasesIglesiaEnPrima[7] = { 0, 0x15, 0x18, 0x1a, 0, 0, 0x17 };
static const int monjesEnRefectorio[7] = { 0, 0x32, 0x22, 0x22, 0x02, 0x02, 0 };
static const int monjesIglesiaEnVisperas[7] = { 0x36, 0x36, 0x26, 0xa6, 0, 0x02, 0 };

static void recrimina(Personaje *p) {
  if (p->estado >= 0x80) return;
  ia_descartar_movimientos(p);
  frases_muestra_ya(0x08);                             /* I order you to come */
  marcador_decrementa_obsequium(2);
  p->estado += 0x80;
  buscador.seBuscaRuta = 0;
}

static void espera_para_comenzar_acto(Personaje *p) {
  if (p->aDondeHaLlegado != p->aDondeVa) { p->contador = 0; return; }
  if (p->lleganLosMonjes != 0) return;
  if (p->guillermoBienColocado >= 1) {
    if (p->contador >= 0x32) {
      p->contador = 0;
      frases_muestra(0x06);                            /* you are late */
      marcador_decrementa_obsequium(2);
    } else {
      if (!mostrandoFrase) {
        if (p->guillermoBienColocado == 2) {
          if (++p->contador >= 0x1e) {
            p->contador = 0;
            frases_muestra(0x2d);                      /* take your place */
            marcador_decrementa_obsequium(2);
          }
          return;
        }
        frases_muestra(p->numFrase);
        logica.avanzarMomentoDia = 1;
      }
      if (logica.avanzarMomentoDia && p->guillermoBienColocado == 2) {
        p->contador = 0;
        logica.avanzarMomentoDia = 0;
        frases_muestra_ya(0x2d);
        marcador_decrementa_obsequium(2);
      }
    }
  } else {
    if (p->contador >= 0xc8) { p->estado = 0x0b; logica.avanzarMomentoDia = 1; }
    else p->contador++;
  }
}

static void comprueba_pos_guillermo(Personaje *p, int x, int y, int ori) {
  p->guillermoBienColocado = 0;
  if (guillermo->e.altura >= 0x0b) return;
  int dif = (guillermo->e.posX ^ x) | (guillermo->e.posY ^ y);
  if (dif >= 0x10) return;
  p->guillermoBienColocado = 2;
  if (dif) return;
  if (guillermo->e.orientacion == ori) p->guillermoBienColocado = 1;
}

static void monjes_en_iglesia_visperas(Personaje *p, int dia) {
  if (dia == 5) {
    if (malaquias->estaMuerto >= 1) { p->numFrase = 0x20; p->lleganLosMonjes = 0; }   /* Malaquias is dead */
    else p->lleganLosMonjes = 1;
    return;
  }
  if (monjesIglesiaEnVisperas[dia - 1]) {
    p->lleganLosMonjes = 0;
    for (int i = 1; i < NUM_PERSONAJES; i++)
      if (monjesIglesiaEnVisperas[dia - 1] & (1 << i)) p->lleganLosMonjes |= personajes[i]->aDondeHaLlegado;
  }
}

static void monjes_en_iglesia_prima(Personaje *p, int dia) {
  if (frasesIglesiaEnPrima[dia - 1]) p->numFrase = frasesIglesiaEnPrima[dia - 1];
  if (monjesIglesiaEnPrima[dia - 1]) {
    p->lleganLosMonjes = 0;
    for (int i = 1; i < NUM_PERSONAJES; i++)
      if (monjesIglesiaEnPrima[dia - 1] & (1 << i)) p->lleganLosMonjes |= personajes[i]->aDondeHaLlegado;
  }
}

static void monjes_en_refectorio(Personaje *p, int dia) {
  p->lleganLosMonjes = 1;
  if (monjesEnRefectorio[dia - 1]) {
    for (int i = 1; i < NUM_PERSONAJES; i++)
      if (monjesEnRefectorio[dia - 1] & (1 << i)) p->lleganLosMonjes &= personajes[i]->aDondeHaLlegado;
    p->lleganLosMonjes ^= 1;
  }
}

static void pasea(Personaje *p) {
  if (malaquias->aDondeVa == POS_ABAD || berengario->aDondeVa == POS_ABAD || bernardo->aDondeVa == POS_ABAD) {
    if (p->aDondeHaLlegado == p->aDondeVa) buscador.seBuscaRuta = 0;
    else {
      p->aDondeVa = 2;
      if ((bernardo->objetos & PERGAMINO) == PERGAMINO) p->aDondeVa = 3;
    }
  } else {
    if ((p->objetos & PERGAMINO) == PERGAMINO) p->aDondeVa = 2;
    if (p->aDondeHaLlegado == p->aDondeVa) p->aDondeVa = (logica.numeroAleatorio & 3) + 2;
  }
}

static void dice_frase_en_tercia(Personaje *p) {
  if (p->estado == 0x0e) { frases_muestra(0x14); p->estado = 0x11; }   /* come here */
  if (p->estado == 0x11 && !mostrandoFrase) { p->estado = 0x12; p->contador = 0; }
  if (p->estado == 0x12) { p->estado = 0x0f; p->aDondeVa = 0; frases_muestra(p->numFrase); return; }
  if (p->estado == 0x0f) {
    if (!mostrandoFrase) p->estado = 0x10;
    else if (!ia_esta_cerca(p, guillermo)) { p->estado = 0x12; recrimina(p); }
  }
}

static void avisa_o_pasea(Personaje *p) {
  if (p->estado == 0x10) pasea(p);
  else if (logica.momentoDia == TERCIA) dice_frase_en_tercia(p);
}

/* states: see VIGASOCO's Abad.cpp (0x0b throws Guillermo out; bit 7: scolding him) */
static void abad_piensa(Personaje *p) {
  if (guillermo->e.posX < 0x60 && (logica.dia == 1 || logica.momentoDia == PRIMA)) p->estado = 0x0b;
  if (logica.momentoDia >= PRIMA && guillermo->e.altura >= 0x16) { p->aDondeVa = 9; p->estado = 0x0b; return; }
  if (p->estado == 0x0b) {
    p->aDondeVa = POS_GUILLERMO;
    if (ia_esta_cerca(p, guillermo) && !logica.haFracasado && !mostrandoFrase) {
      frases_muestra(0x0e);                            /* leave this abbey for ever */
      logica.haFracasado = 1;
    }
    return;
  }
  if (motor.numPantalla == 0x0d && logica.opcionPersonajeCamara == 0) {   /* Guillermo in his cell */
    if (ia_esta_cerca(p, guillermo)) { p->aDondeVa = POS_GUILLERMO; frases_muestra(0x29); p->estado = 0x0b; }
    else p->aDondeVa = 2;
    return;
  }
  if (p->aDondeHaLlegado == p->aDondeVa && p->aDondeHaLlegado == 2 && (p->objetos & PERGAMINO) == PERGAMINO) {
    logica.pergaminoGuardado = 1;
    p->mascaraObjetos = 0;
    logica_deja_objeto(p);
    logica.cntMovimiento = 0;
    if (p->estado == 0x15 && !(p->objetos & PERGAMINO)) { p->estado = 0x10; logica.avanzarMomentoDia = 1; return; }
  }
  if (p->estado == 0x15) { p->aDondeVa = 2; return; }
  if (p->estado >= 0x80) {
    if (!mostrandoFrase) p->estado &= 0x7f;
    else { p->aDondeVa = POS_GUILLERMO; return; }
  }
  if (logica.momentoDia == VISPERAS) {
    p->estado = 5;
    comprueba_pos_guillermo(p, 0x84, 0x4b, ABAJO);
    p->aDondeVa = 0;
    p->numFrase = 0x17;                                /* let us pray */
    monjes_en_iglesia_visperas(p, logica.dia);
    espera_para_comenzar_acto(p);
    return;
  }
  if (logica.momentoDia == PRIMA) {
    p->estado = 0x0e;
    comprueba_pos_guillermo(p, 0x84, 0x4b, ABAJO);
    p->aDondeVa = 0;
    p->numFrase = 0x17;
    monjes_en_iglesia_prima(p, logica.dia);
    espera_para_comenzar_acto(p);
    return;
  }
  if (logica.momentoDia == SEXTA) {
    p->estado = 0x10;
    comprueba_pos_guillermo(p, 0x38, 0x39, ABAJO);
    p->aDondeVa = 1;
    p->numFrase = 0x19;                                /* you may eat */
    monjes_en_refectorio(p, logica.dia);
    espera_para_comenzar_acto(p);
    return;
  }
  if (logica.momentoDia == COMPLETAS && p->estado == 5) {
    p->estado = 6;
    if (motor.numPantalla == 0x22) frases_muestra(0x0d);   /* you may go to your cells */
    return;
  }
  if (p->guillermoHaCogidoElPergamino) {
    p->aDondeVa = POS_GUILLERMO;
    if ((p->objetos & PERGAMINO) == PERGAMINO) {
      p->estado = 0x15;
      p->aDondeHaLlegado = POS_GUILLERMO;
      p->guillermoHaCogidoElPergamino = 0;
    } else if (ia_esta_cerca(p, guillermo)) {
      if (p->contador >= 0xc8) { p->contador = 0; frases_muestra(0x05); marcador_decrementa_obsequium(2); }
      p->contador++;
    } else p->contador = 0xc9;
    return;
  }
  if (logica.momentoDia == COMPLETAS) {
    if (p->estado == 6) {
      if (!mostrandoFrase) { p->contador = 0; p->aDondeVa = 5; ia_si_ha_llegado_avanza_estado(p); }
      return;
    }
    if (p->estado == 7) {
      if (motor.numPantalla == 0x3e) p->estado = 9;
      else if (ia_esta_cerca(p, guillermo)) { p->estado = 8; frases_muestra(0x10); }   /* go into your cell */
      else if (++p->contador >= 0x32) p->estado = 8;
      return;
    }
    if (p->estado == 8) {
      if (motor.numPantalla == 0x3e) p->estado = 9;
      else {
        if (++p->contador >= 0x32) p->contador = 0x32;
        if (ia_esta_cerca(p, guillermo)) {
          if (p->contador == 0x32) { p->contador = 0; frases_muestra(0x10); marcador_decrementa_obsequium(2); }
        } else p->aDondeVa = POS_GUILLERMO;
      }
      return;
    }
    if (p->estado == 9) {
      if (motor.numPantalla == 0x3e) { p->aDondeVa = 6; ia_si_ha_llegado_avanza_estado(p); }
      else { ia_descartar_movimientos(p); p->estado = 8; p->aDondeVa = POS_GUILLERMO; }
      return;
    }
    if (p->estado == 0x0a) { logica.avanzarMomentoDia = 1; logica.mascaraPuertas &= 0xf7; }
    return;
  }
  if (logica.momentoDia == NOCHE) {
    p->aDondeVa = 2;
    if (p->estado == 0x0a && p->aDondeHaLlegado == 2) { p->contador = 0; p->estado = 0x0c; }
    if (p->estado == 0x0c) {                           /* asleep */
      if (guillermo->e.posX >= 0x60) {
        p->contador++;
        if (p->contador >= 0xfa || (logica.dia == 5 && (guillermo->objetos & LLAVE1) == LLAVE1)) p->estado = 0x0d;
      }
      return;
    }
    if (p->estado == 0x0d) {                           /* awake: looking for Guillermo */
      if (guillermo->e.posX < 0x60 || motor.numPantalla == 0x3e) { p->estado = 0x0c; p->contador = 0x32; }
      else { if (ia_esta_cerca(p, guillermo)) p->estado = 0x0b; p->aDondeVa = POS_GUILLERMO; }
    }
    return;
  }
  if (logica.dia == 1) {
    if (logica.momentoDia != NONA) return;
    if (p->estado == 4) {
      p->aDondeVa = 2;
      if (p->aDondeHaLlegado == 2) logica.avanzarMomentoDia = 1;
      return;
    }
    if (p->estado == 0) {                              /* waiting for Guillermo at the entrance */
      if (ia_esta_cerca(p, guillermo)) { frases_muestra(0x01); p->estado = 1; p->aDondeVa = POS_GUILLERMO; }
      else p->aDondeVa = 3;
      return;
    }
    if (ia_esta_cerca(p, guillermo)) {
      if (p->estado == 1) {
        if (p->aDondeVa == 4 && !mostrandoFrase) p->estado = 2;
        else if (!mostrandoFrase) { frases_muestra(0x02); p->aDondeVa = 4; }
      }
      if (p->estado == 2) {
        p->aDondeVa = 4;
        if (p->aDondeHaLlegado == 4 && !mostrandoFrase) p->estado = 3;
      }
      if (p->estado == 3) {
        if (p->aDondeVa == 5 && !mostrandoFrase) p->estado = 0x1f;
        else if (!mostrandoFrase) { frases_muestra(0x03); p->aDondeVa = 5; }
      }
      if (p->estado == 0x1f) {
        p->aDondeVa = 5;
        if (p->aDondeHaLlegado == 5 && !mostrandoFrase) { p->estado = 4; frases_muestra(0x07); }   /* your cell */
      }
    } else { recrimina(p); p->aDondeVa = POS_GUILLERMO; }
    return;
  }
  if (logica.dia == 2) { p->numFrase = 0x16; avisa_o_pasea(p); return; }   /* the library is secret */
  if (logica.dia == 3) {
    if (p->estado == 0x10 && logica.momentoDia == TERCIA) {
      if (ia_esta_cerca(p, guillermo)) p->aDondeVa = 7;
      else {
        if (jorge->estado >= 0x1e) { jorge->estado--; return; }
        logica.avanzarMomentoDia = 0;
        recrimina(p);
      }
    } else { p->numFrase = 0x30; avisa_o_pasea(p); }  /* meet the oldest monk */
    return;
  }
  if (logica.dia == 4) { p->numFrase = 0x11; avisa_o_pasea(p); return; }   /* Bernardo has come */
  if (logica.dia == 5) {
    if (logica.momentoDia == NONA) {
      if (p->aDondeHaLlegado == 8) {                   /* at Severino's door */
        if (p->contador == 0) plat_sound(SND_APORREAR);
        if (++p->contador >= 0x1e) { p->estado = 0x10; frases_muestra(0x1c); logica.avanzarMomentoDia = 1; }
      } else if (p->aDondeVa == 8 || p->estado == 0x13) {
        p->contador = 0;
        if (p->estado == 0x13) { if (ia_esta_cerca(p, guillermo)) p->aDondeVa = 8; else recrimina(p); }
        else if (!mostrandoFrase) p->estado = 0x13;
      } else { frases_muestra_ya(0x1b); p->aDondeVa = 8; }   /* we must find Severino */
    } else { p->numFrase = 0x1d; avisa_o_pasea(p); }
    return;
  }
  if (logica.dia == 6) { p->numFrase = 0x1e; avisa_o_pasea(p); return; }
  if (logica.dia == 7) {
    p->numFrase = 0x25;
    if (logica.momentoDia == TERCIA) logica.haFracasado = 1;
    avisa_o_pasea(p);
  }
}

/* ================================================================== Berengario */
static const Entidad posBerengario[6] = {
  P(ABAJO, 0x8c, 0x48, 0x02),                          /* the church */
  P(ARRIBA, 0x32, 0x35, 0x02),                         /* the refectory */
  P(IZQUIERDA, 0x3d, 0x5c, 0x0f),                      /* his table in the scriptorium */
  P(DERECHA, 0xbc, 0x15, 0x02),                        /* the monks' cells */
  P(ARRIBA, 0x52, 0x67, 0x04),                         /* the foot of the stairs to the scriptorium */
  P(ARRIBA, 0x68, 0x57, 0x02),                         /* Severino's cell */
};

void berengario_capucha(Personaje *p, int puesta) {
  p->datosCara[0] = puesta ? 0xb35b : 0xb22f;          /* the hooded figure, or his face */
  p->datosCara[1] = p->datosCara[0] + 0x32;
}

static void berengario_piensa(Personaje *p) {
  if (!p->estaVivo) { buscador.seBuscaRuta = 0; return; }
  if (logica.momentoDia == SEXTA) { p->aDondeVa = 1; return; }
  if (logica.momentoDia == PRIMA) { p->aDondeVa = 0; return; }
  if (logica.momentoDia == COMPLETAS) { p->aDondeVa = 3; return; }
  if (logica.momentoDia == NOCHE) {
    if (logica.dia == 3) {
      if (p->estado == 6) {
        p->mascaraObjetos = LIBRO;
        if (p->aDondeHaLlegado == 3) p->aDondeVa = 4;
        else {
          p->aDondeVa = POS_LIBRO;
          if ((p->objetos & LIBRO) == LIBRO) {
            if (p->aDondeHaLlegado == 5) {
              p->estaVivo = 0;
              p->e.posX = p->e.posY = p->e.altura = 0;
              logica.avanzarMomentoDia = 1;
            }
            p->aDondeVa = 5;
          }
        }
        return;
      }
      if (p->aDondeHaLlegado == 3) { berengario_capucha(p, 1); p->estado = 6; return; }
    }
    p->aDondeVa = 3;
    return;
  }
  if (logica.momentoDia == VISPERAS) {
    if (logica.dia == 2 && malaquias->estado < 4) buscador.seBuscaRuta = 0;
    else { p->estado = 1; p->aDondeVa = 0; }
    return;
  }
  if (logica.dia < 3) {
    if (p->estado == 4) {                              /* waiting for Guillermo to leave the manuscript */
      p->contadorPergamino++;
      if (p->contadorPergamino < 0x41 && motor.numPantalla == 0x40) {
        if (!(guillermo->objetos & PERGAMINO)) p->estado = 0;
      } else { p->estado = 5; logica.duracionMomentoDia = 0; }
      return;
    }
    if (p->estado == 5) {
      p->aDondeVa = POS_ABAD;
      if (p->aDondeHaLlegado == POS_ABAD) {
        p->estado = 0;
        abad->guillermoHaCogidoElPergamino = 1;
        abad->contador = 0xc9;
        p->estado2 |= 1;
      }
      return;
    }
    if (p->aDondeHaLlegado == 2 && !(p->estado2 & 1) && (guillermo->objetos & PERGAMINO) == PERGAMINO) {
      p->contadorPergamino = 0;
      p->estado = 4;
      if (ia_esta_cerca(p, guillermo)) frases_muestra(0x04);   /* leave the manuscript or I'll warn the abbot */
      else { p->estado = 5; logica.duracionMomentoDia = 0; }
      return;
    }
    if ((malaquias->estado2 & 0x40) == 0x40 && guillermo->e.altura >= 0x0d) {
      if (!(p->estado2 & 0x10)) {
        p->aDondeVa = POS_GUILLERMO;
        if (ia_esta_cerca(p, guillermo) && !mostrandoFrase) {
          p->aDondeHaLlegado = POS_GUILLERMO;
          ia_descartar_movimientos(p);
          p->estado2 |= 0x10;
          frases_muestra(0x35);                        /* the best copyists */
          buscador.seBuscaRuta = 0;
        }
        return;
      }
      if (!(p->estado2 & 0x08)) {
        p->aDondeVa = 2;
        if (ia_esta_cerca(p, guillermo)) {
          if (p->aDondeHaLlegado == 2 && !mostrandoFrase) { p->estado2 |= 0x08; frases_muestra(0x36); }   /* Venacio */
          return;
        }
      }
    }
    p->estado = 0;
    p->aDondeVa = 2;
  }
}

/* ================================================================== Severino */
static const Entidad posSeverino[4] = {
  P(ABAJO, 0x8c, 0x4b, 0x02),                          /* the church */
  P(ARRIBA, 0x36, 0x35, 0x02),                         /* the refectory */
  P(DERECHA, 0x68, 0x55, 0x00),                        /* his cell */
  P(DERECHA, 0xc9, 0x2a, 0x00),                        /* by the monks' cells */
};

static void severino_piensa(Personaje *p) {
  if (!p->estaVivo) { buscador.seBuscaRuta = 0; return; }
  switch (logica.momentoDia) {
  case NOCHE: case COMPLETAS: p->aDondeVa = 2; p->aDondeHaLlegado = 2; return;
  case PRIMA:
    if (mostrandoFrase && p->aDondeVa == POS_GUILLERMO) return;
    p->aDondeVa = 0;
    if (logica.dia == 5 && !(p->estado & 1)) {
      if (guillermo->e.posX < 0x60) p->estado |= 1;
      else {
        p->aDondeVa = POS_GUILLERMO;
        if (p->aDondeHaLlegado == POS_GUILLERMO) { frases_muestra_ya(0x0f); p->estado |= 1; }   /* a strange book */
      }
    }
    return;
  case SEXTA: p->aDondeVa = 1; return;
  case TERCIA: case NONA:
    if (!(p->estado & 2) && (p->aDondeHaLlegado >= 2 || p->aDondeHaLlegado == POS_GUILLERMO) && logica.dia >= 2 &&
        abad->aDondeVa != POS_GUILLERMO) {
      if (!(p->estado & 4) && !mostrandoFrase && ia_esta_cerca(p, guillermo)) {
        p->estado = 4;
        p->aDondeVa = POS_GUILLERMO;
        frases_muestra(0x37);                          /* I am Severino */
        return;
      }
      if (p->estado & 4) {
        p->aDondeVa = POS_GUILLERMO;
        if (!mostrandoFrase) { p->aDondeVa = 2; p->aDondeHaLlegado = 3; p->estado |= 2; }
        return;
      }
    }
    if (p->aDondeHaLlegado == POS_GUILLERMO) {
      if (!mostrandoFrase) { frases_muestra(0x26); logica.avanzarMomentoDia = 1; }   /* Berengario's black stains */
      return;
    }
    if (p->aDondeHaLlegado == 2) {
      if (logica.dia == 5) { buscador.seBuscaRuta = 0; return; }
      if (logica.dia == 4 && logica.momentoDia == TERCIA) {
        p->aDondeVa = POS_GUILLERMO;
        if (ia_esta_cerca(p, guillermo)) frases_muestra(0x2c);   /* wait, brother */
        return;
      }
      p->aDondeVa = 3;
      return;
    }
    p->aDondeVa = 2;
    return;
  default: p->aDondeVa = 0;
  }
}

/* ================================================================== Jorge */
static const Entidad posJorge[2] = {
  P(DERECHA, 0xbc, 0x15, 0x02),                        /* the monks' cells */
  P(DERECHA, 0x19, 0x2b, 0x1a),                        /* the lit room of the library */
};

static void jorge_piensa(Personaje *p) {
  if (!p->estaActivo) { buscador.seBuscaRuta = 0; return; }
  if (logica.dia == 3) {
    if (logica.momentoDia == PRIMA) { buscador.seBuscaRuta = 0; return; }
    if (logica.momentoDia == TERCIA) {
      buscador.seBuscaRuta = 0;
      if (p->estado == 0x1e) { if (!mostrandoFrase) p->estado = 0x1f; return; }
      if (p->estado == 0x1f) {
        if (ia_esta_cerca(p, guillermo)) { frases_muestra(0x32); logica.avanzarMomentoDia = 1; }   /* be welcome */
        return;
      }
      if (ia_esta_cerca(p, guillermo)) { frases_muestra_ya(0x31); p->estado = 0x1e; }   /* the abbot introduces him */
      return;
    }
    if (logica.momentoDia == SEXTA) {
      p->aDondeVa = 0; p->estado = 0;
      if (p->aDondeHaLlegado == 0) p->estaActivo = 0;
      return;
    }
  }
  if (logica.dia >= 6) {
    if (p->estado == 0x0b) {
      if (!mostrandoFrase) { logica_deja_objeto(p); p->estado = 0x0c; }   /* he leaves the book */
      buscador.seBuscaRuta = 0;
      return;
    }
    if (p->estado == 0x0c) {
      if ((guillermo->objetos & LIBRO) == LIBRO) { frases_muestra(0x2e); p->estado = 0x0d; }   /* the Coena Cipriani */
      buscador.seBuscaRuta = 0;
      return;
    }
    if (p->estado == 0x0d) {
      if (!(guillermo->objetos & GUANTES)) {
        if (!logica.haFracasado)
          logica.cntLeeLibroSinGuantes = (motor.numPantalla == 0x72 || !mostrandoFrase) ? 0xff : 0x01;
      } else if (!mostrandoFrase) { frases_muestra(0x23); p->estado = 0x0e; }   /* my master wears gloves */
      buscador.seBuscaRuta = 0;
      return;
    }
    if (p->estado == 0x0e) {
      if (!mostrandoFrase) { p->contadorHuida = 0; p->estado = 0x0f; frases_muestra(0x2f); }   /* too late */
      buscador.seBuscaRuta = 0;
      return;
    }
    if (p->estado == 0x0f) {
      if (++p->contadorHuida == 0x28) {               /* he runs off with the book, in the dark */
        marcador_rect(0, 0, 32, 160, 3); marcador_rect(32, 0, 256, 160, 3); marcador_rect(288, 0, 32, 160, 3);
        p->aDondeVa = 1;
        motor.pantallaIluminada = 0;
        guillermo->objetos &= 0x7f;
        marcador_dibuja_objetos(guillermo->objetos, 0x80);
        acciones_coloca_objeto(0, 0, 0, 0);
        p->estado = 0x10;
      } else buscador.seBuscaRuta = 0;
      return;
    }
    if (p->estado == 0x10) {
      if (p->aDondeHaLlegado == 1 && motor.numPantalla == 0x67 && guillermo->e.altura < 0x1e) {
        logica.haFracasado = 1;
        logica.investigacionCompleta = 1;              /* the end */
      }
      return;
    }
    if (motor.numPantalla == 0x73) {                   /* the room behind the mirror */
      logica.bonus |= 0x0800;
      frases_muestra_ya(0x21);                         /* here is your reward */
      p->estado = 0x0b;
    }
    buscador.seBuscaRuta = 0;
  }
}

/* ================================================================== Bernardo */
static const Entidad posBernardo[5] = {
  P(ABAJO, 0x8c, 0x48, 0x02),                          /* the church */
  P(ARRIBA, 0x32, 0x35, 0x02),                         /* the refectory */
  P(IZQUIERDA, 0x3d, 0x5c, 0x0f),                      /* his table in the scriptorium */
  P(DERECHA, 0xbc, 0x15, 0x02),                        /* the monks' cells */
  P(ARRIBA, 0x88, 0xa8, 0x00),                         /* the abbey's way out */
};

static void bernardo_piensa(Personaje *p) {
  if (!p->estaEnLaAbadia) { buscador.seBuscaRuta = 0; return; }
  if (logica.momentoDia == SEXTA) { p->aDondeVa = 1; return; }
  if (logica.momentoDia == PRIMA) { p->aDondeVa = 0; return; }
  if (logica.dia == 5) {
    if (p->aDondeHaLlegado == 4) { p->estaEnLaAbadia = 0; p->e.posX = p->e.posY = p->e.altura = 0; }
    p->aDondeVa = 4;
  }
  if (logica.momentoDia == COMPLETAS || logica.momentoDia == NOCHE) { p->aDondeVa = 3; return; }
  if (logica.momentoDia == VISPERAS) { p->aDondeVa = 0; return; }
  if (p->estado == 0x14) {
    if (p->aDondeHaLlegado == p->aDondeVa) p->aDondeVa = logica.numeroAleatorio & 3;
    return;
  }
  if (logica.dia == 4 && p->aDondeVa == POS_ABAD && (abad->objetos & PERGAMINO) == PERGAMINO) {
    p->estado = 0x14; p->aDondeVa = 1; abad->estado = 0x15;
    return;
  }
  if ((p->objetos & PERGAMINO) == PERGAMINO) { p->aDondeVa = POS_ABAD; p->mascaraObjetos = 0; return; }
  if (logica.pergaminoGuardado || (abad->objetos & PERGAMINO) == PERGAMINO || abad->estado == 0x0b) {
    p->aDondeVa = 2; p->estado = 0x14;
    return;
  }
  logica.pergaminoGuardado = 0;
  logica.duracionMomentoDia = 0;
  if ((guillermo->objetos & PERGAMINO) == PERGAMINO) {
    if (p->estado == 7) {
      p->aDondeVa = POS_GUILLERMO;
      if (ia_esta_cerca(p, guillermo) && !mostrandoFrase) { frases_muestra(0x05); marcador_decrementa_obsequium(2); }
    } else if (ia_esta_cerca(p, guillermo)) p->aDondeVa = 3;
    else p->estado = 7;
  } else p->aDondeVa = POS_PERGAMINO;
}

/* ================================================================== the 8 characters */
static void monje(Personaje *p, Sprite *s, void (*piensa)(Personaje *), const Entidad *pos, int cara, int puertas) {
  ia_init(p, s, ANIM_MONJE);
  p->piensa = piensa;
  p->posiciones = pos;
  p->datosCara[0] = cara; p->datosCara[1] = cara + 0x32;
  p->mascarasPuertasBusqueda = puertas;
}

void monjes_crea(Personaje *pj, Sprite *spr) {
  for (int i = 0; i < NUM_PERSONAJES; i++) personajes[i] = &pj[i];
  guillermo_init(&pj[GUILLERMO], &spr[GUILLERMO]);
  ia_init(&pj[ADSO], &spr[ADSO], ANIM_ADSO);
  pj[ADSO].run = adso_run;
  pj[ADSO].piensa = adso_piensa;
  pj[ADSO].posiciones = posAdso;
  pj[ADSO].mascarasPuertasBusqueda = 0x3c;
  pj[ADSO].despY = -32;
  monje(&pj[MALAQUIAS], &spr[MALAQUIAS], malaquias_piensa, posMalaquias, 0xb1cb, 0x3f);
  pj[MALAQUIAS].avanzaAnimacionOMueve = malaquias_avanza;
  monje(&pj[ABAD], &spr[ABAD], abad_piensa, posAbad, 0xb167, 0x3f);
  monje(&pj[BERENGARIO], &spr[BERENGARIO], berengario_piensa, posBerengario, 0xb22f, 0x3f);
  monje(&pj[SEVERINO], &spr[SEVERINO], severino_piensa, posSeverino, 0xb103, 0x2f);
  monje(&pj[JORGE], &spr[JORGE], jorge_piensa, posJorge, 0xb2f7, 0x3f);
  monje(&pj[BERNARDO], &spr[BERNARDO], bernardo_piensa, posBernardo, 0xb293, 0x3f);
}
