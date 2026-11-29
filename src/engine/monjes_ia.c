/*
 * ABADIA47 - what the monks think: where each goes at each hour, what they say, what they do to Guillermo.
 * C translation of VIGASOCO's Abadia driver (Severino.cpp, Bernardo.cpp, Jorge.cpp, Berengario.cpp, Malaquias.cpp,
 * Abad.cpp: piensa) by Manuel Abadia, (c) 2003-2005 the VIGASOCO Project Team - VIGASOCO's licence (LICENSE),
 * credits in NOTICE. aDondeVa is an index in the monk's places (monjes.c) or POS_GUILLERMO, POS_ABAD, ...
 */
#include "plat.h"
#include "cpc.h"
#include "motor.h"
#include "entidades.h"
#include "buscador.h"
#include "personajes.h"
#include "marcador.h"
#include "logica.h"

#define G (logica.personajes[0])
#define ABAD ((Abad *)logica.personajes[3])
#define NO_BUSCA() (buscador.seBuscaRuta = 0)

/* ------------------------------------------------------------------ Severino */
void severino_piensa(PersonajeIA *c) {
  Severino *s = (Severino *)c;
  int *est = &c->p.estado;
  if (!s->estaVivo) { NO_BUSCA(); return; }
  switch (logica.momentoDia) {
  case NOCHE: case COMPLETAS: c->aDondeVa = 2; c->aDondeHaLlegado = 2; return;
  case PRIMA:
    if (frases_mostrando() && c->aDondeVa == POS_GUILLERMO) return;
    c->aDondeVa = 0;
    if (logica.dia == 5 && !(*est & 1)) {
      if (G->e.posX < 0x60) *est |= 1;
      else {
        c->aDondeVa = POS_GUILLERMO;
        if (c->aDondeHaLlegado == POS_GUILLERMO) { frases_muestra_ya(0x0f); *est |= 1; }
      }
    }
    return;
  case SEXTA: c->aDondeVa = 1; return;
  case TERCIA: case NONA:
    if (!(*est & 2) && (c->aDondeHaLlegado >= 2 || c->aDondeHaLlegado == POS_GUILLERMO) && logica.dia >= 2 &&
        ABAD->ia.aDondeVa != POS_GUILLERMO) {
      if (!(*est & 4) && !frases_mostrando() && ia_esta_cerca(c, G)) {
        *est = 4; c->aDondeVa = POS_GUILLERMO; frases_muestra(0x37); return;
      }
      if (*est & 4) {
        c->aDondeVa = POS_GUILLERMO;
        if (!frases_mostrando()) { c->aDondeVa = 2; c->aDondeHaLlegado = 3; *est |= 2; }
        return;
      }
    }
    if (c->aDondeHaLlegado == POS_GUILLERMO) {
      if (!frases_mostrando()) { frases_muestra(0x26); logica.avanzarMomentoDia = 1; }
      return;
    }
    if (c->aDondeHaLlegado == 2) {
      if (logica.dia == 5) { NO_BUSCA(); return; }
      if (logica.dia == 4 && logica.momentoDia == TERCIA) {
        c->aDondeVa = POS_GUILLERMO;
        if (ia_esta_cerca(c, G)) frases_muestra(0x2c);
        return;
      }
      c->aDondeVa = 3;
      return;
    }
    c->aDondeVa = 2;
    return;
  default: c->aDondeVa = 0;
  }
}

/* ------------------------------------------------------------------ Bernardo Gui */
void bernardo_piensa(PersonajeIA *c) {
  Bernardo *b = (Bernardo *)c;
  Personaje *p = &c->p;
  if (!b->estaEnLaAbadia) { NO_BUSCA(); return; }
  if (logica.momentoDia == SEXTA) { c->aDondeVa = 1; return; }
  if (logica.momentoDia == PRIMA) { c->aDondeVa = 0; return; }
  if (logica.dia == 5) {
    if (c->aDondeHaLlegado == 4) { b->estaEnLaAbadia = 0; p->e.posX = p->e.posY = p->e.altura = 0; }
    c->aDondeVa = 4;
  }
  if (logica.momentoDia == COMPLETAS || logica.momentoDia == NOCHE) { c->aDondeVa = 3; return; }
  if (logica.momentoDia == VISPERAS) { c->aDondeVa = 0; return; }
  if (p->estado == 0x14) {
    if (c->aDondeHaLlegado == c->aDondeVa) c->aDondeVa = logica.numeroAleatorio & 3;
    return;
  }
  if (logica.dia == 4 && c->aDondeVa == POS_ABAD && (ABAD->ia.p.objetos & PERGAMINO)) {
    p->estado = 0x14; c->aDondeVa = 1; ABAD->ia.p.estado = 0x15; return;
  }
  if (p->objetos & PERGAMINO) { c->aDondeVa = POS_ABAD; p->mascaraObjetos = 0; return; }
  if (logica.pergaminoGuardado || (ABAD->ia.p.objetos & PERGAMINO) || ABAD->ia.p.estado == 0x0b) {
    c->aDondeVa = 2; p->estado = 0x14; return;
  }
  logica.pergaminoGuardado = 0;
  logica.duracionMomentoDia = 0;
  if (G->objetos & PERGAMINO) {
    if (p->estado == 7) {
      c->aDondeVa = POS_GUILLERMO;
      if (ia_esta_cerca(c, G) && !frases_mostrando()) { frases_muestra(0x05); marcador_decrementa_obsequium(2); }
    } else if (ia_esta_cerca(c, G)) c->aDondeVa = 3;
    else p->estado = 7;
  } else c->aDondeVa = POS_PERGAMINO;
}

/* ------------------------------------------------------------------ Jorge */
void jorge_piensa(PersonajeIA *c) {
  Jorge *j = (Jorge *)c;
  int *est = &c->p.estado;
  if (!j->estaActivo) { NO_BUSCA(); return; }
  if (logica.dia == 3) {
    if (logica.momentoDia == PRIMA) { NO_BUSCA(); return; }
    if (logica.momentoDia == TERCIA) {
      NO_BUSCA();
      if (*est == 0x1e) { if (!frases_mostrando()) *est = 0x1f; return; }
      if (*est == 0x1f) {
        if (ia_esta_cerca(c, G)) { frases_muestra(0x32); logica.avanzarMomentoDia = 1; }
        return;
      }
      if (ia_esta_cerca(c, G)) { frases_muestra_ya(0x31); *est = 0x1e; }
      return;
    }
    if (logica.momentoDia == SEXTA) {
      c->aDondeVa = 0; *est = 0;
      if (c->aDondeHaLlegado == 0) j->estaActivo = 0;
      return;
    }
  }
  if (logica.dia >= 6) {                               /* the library's end */
    if (*est == 0x0b) {
      if (!frases_mostrando()) { logica_deja_objeto(&c->p); *est = 0x0c; }
      NO_BUSCA(); return;
    }
    if (*est == 0x0c) {
      if (G->objetos & LIBRO) { frases_muestra(0x2e); *est = 0x0d; }
      NO_BUSCA(); return;
    }
    if (*est == 0x0d) {
      if (!(G->objetos & GUANTES)) {
        if (!logica.haFracasado)
          logica.cntLeeLibroSinGuantes = (motor.numPantalla == 0x72 || !frases_mostrando()) ? 0xff : 0x01;
      } else if (!frases_mostrando()) { frases_muestra(0x23); *est = 0x0e; }
      NO_BUSCA(); return;
    }
    if (*est == 0x0e) {
      if (!frases_mostrando()) { j->contadorHuida = 0; *est = 0x0f; frases_muestra(0x2f); }
      NO_BUSCA(); return;
    }
    if (*est == 0x0f) {
      if (++j->contadorHuida == 0x28) {                /* Jorge runs off with the book: darkness */
        gen_limpia_pantalla(0);
        c->aDondeVa = 1;
        motor.pantallaIluminada = 0;
        G->objetos &= 0x7f;
        marcador_dibuja_objetos(G->objetos, 0x80);
        Objeto *o = &objetos[0];
        o->seHaCogido = o->seEstaCogiendo = 0; o->personaje = 0;
        o->e.posX = o->e.posY = o->e.altura = 0; o->e.orientacion = DERECHA;
        *est = 0x10;
      } else NO_BUSCA();
      return;
    }
    if (*est == 0x10) {
      if (c->aDondeHaLlegado == 1 && motor.numPantalla == 0x67 && G->e.altura < 0x1e) {
        logica.haFracasado = 1; logica.investigacionCompleta = 1;
      }
      return;
    }
    if (motor.numPantalla == 0x73) { logica.bonus |= 0x0800; frases_muestra_ya(0x21); *est = 0x0b; }
    NO_BUSCA();
  }
}

/* ------------------------------------------------------------------ Berengario */
#define MALAQUIAS ((Malaquias *)logica.personajes[2])

static int guillermo_tiene_pergamino(Berengario *b) {
  if (b->estado2 & 1) return 0;
  return (G->objetos & PERGAMINO) != 0;
}

void berengario_capucha(Berengario *b, int puesta) { monje_cara(&b->ia, puesta ? 0xb35b : 0xb22f); b->encapuchado = puesta; }

void berengario_piensa(PersonajeIA *c) {
  Berengario *b = (Berengario *)c;
  Personaje *p = &c->p;
  int *est = &p->estado;
  if (!b->estaVivo) { NO_BUSCA(); return; }
  if (logica.momentoDia == SEXTA) { c->aDondeVa = 1; return; }
  if (logica.momentoDia == PRIMA) { c->aDondeVa = 0; return; }
  if (logica.momentoDia == COMPLETAS) { c->aDondeVa = 3; return; }
  if (logica.momentoDia == NOCHE) {
    if (logica.dia == 3) {                             /* the hooded monk takes the book */
      if (*est == 6) {
        p->mascaraObjetos = LIBRO;
        if (c->aDondeHaLlegado == 3) c->aDondeVa = 4;
        else {
          c->aDondeVa = POS_LIBRO;
          if (p->objetos & LIBRO) {
            if (c->aDondeHaLlegado == 5) {
              b->estaVivo = 0;
              p->e.posX = p->e.posY = p->e.altura = 0;
              logica.avanzarMomentoDia = 1;
            }
            c->aDondeVa = 5;
          }
        }
        return;
      }
      if (c->aDondeHaLlegado == 3) { berengario_capucha(b, 1); *est = 6; return; }
    }
    c->aDondeVa = 3;
    return;
  }
  if (logica.momentoDia == VISPERAS) {
    if (logica.dia == 2 && MALAQUIAS->ia.p.estado < 0x04) NO_BUSCA();
    else { *est = 1; c->aDondeVa = 0; }
    return;
  }
  if (logica.dia < 3) {
    if (*est == 4) {
      b->contador++;
      if (b->contador < 0x41 && motor.numPantalla == 0x40) { if (!(G->objetos & PERGAMINO)) *est = 0; }
      else { *est = 5; logica.duracionMomentoDia = 0; }
      return;
    }
    if (*est == 5) {                                   /* he tells the Abbot */
      c->aDondeVa = POS_ABAD;
      if (c->aDondeHaLlegado == POS_ABAD) {
        *est = 0;
        ABAD->guillermoHaCogidoElPergamino = 1;
        ABAD->contador = 0xc9;
        b->estado2 |= 1;
      }
      return;
    }
    if (c->aDondeHaLlegado == 2 && guillermo_tiene_pergamino(b)) {
      b->contador = 0;
      *est = 4;
      if (ia_esta_cerca(c, G)) frases_muestra(0x04);
      else { *est = 5; logica.duracionMomentoDia = 0; }
      return;
    }
    if ((MALAQUIAS->estado2 & 0x40) && G->e.altura >= 0x0d) {
      if (!(b->estado2 & 0x10)) {
        c->aDondeVa = POS_GUILLERMO;
        if (ia_esta_cerca(c, G) && !frases_mostrando()) {
          c->aDondeHaLlegado = POS_GUILLERMO;
          ia_descarta(c);
          b->estado2 |= 0x10;
          frases_muestra(0x35);
          NO_BUSCA();
        }
        return;
      }
      if (!(b->estado2 & 0x08)) {
        c->aDondeVa = 2;
        if (ia_esta_cerca(c, G)) {
          if (c->aDondeHaLlegado == 2 && !frases_mostrando()) { b->estado2 |= 0x08; frases_muestra(0x36); }
          return;
        }
      }
    }
    *est = 0;
    c->aDondeVa = 2;
  }
}

/* ------------------------------------------------------------------ Malaquias */
#define BERENGARIO ((Berengario *)logica.personajes[4])
#define SEVERINO ((Severino *)logica.personajes[5])
#define BERNARDO ((Bernardo *)logica.personajes[7])

void malaquias_piensa(PersonajeIA *c) {
  Malaquias *m = (Malaquias *)c;
  Personaje *p = &c->p;
  int *est = &p->estado;
  if (m->estaMuerto == 2) { NO_BUSCA(); return; }
  if (m->estaMuerto == 1) {                            /* the poisoned monk rises away */
    c->soloSprite = 1;
    if (++p->e.altura >= 0x14) { p->e.posX = p->e.posY = p->e.altura = 0; m->estaMuerto = 2; c->aDondeHaLlegado = 0; c->soloSprite = 0; }
    NO_BUSCA();
    return;
  }
  if (ABAD->ia.p.estado == 0x0b) { NO_BUSCA(); return; }
  if (logica.momentoDia == NOCHE || logica.momentoDia == COMPLETAS) { c->aDondeVa = 7; *est = 0x08; return; }
  if (logica.momentoDia == VISPERAS) {
    if (*est == 0x0c) {                                /* he tells the Abbot Guillermo stayed in the scriptorium */
      c->aDondeVa = POS_ABAD;
      if (c->aDondeHaLlegado == POS_ABAD) { ABAD->ia.p.estado = 0x0b; *est = 0x06; }
      return;
    }
    if (*est == 0x00) {
      p->mascaraObjetos = LLAVE3;
      c->aDondeVa = 6;
      if (c->aDondeHaLlegado == 6) *est = 0x02; else return;
    }
    if (*est < 0x04) {
      if (G->e.altura >= 0x0c) c->aDondeVa = POS_GUILLERMO;
      else { *est = 0x04; return; }
      if (*est == 0x02) {
        if (ia_esta_cerca(c, G)) { frases_muestra_ya(0x09); *est = 0x03; m->contador = 0; }
        return;
      }
      if (*est == 0x03) {
        if (++m->contador >= 0xfa) { frases_muestra_ya(0x0a); *est = 0x0c; }
        return;
      }
    }
    if (*est == 0x04) {
      c->aDondeVa = 4;
      if (c->aDondeHaLlegado == 4) {
        if ((BERENGARIO->estaVivo && BERENGARIO->ia.p.e.posX < 0x62) || (BERNARDO->estaEnLaAbadia && BERNARDO->ia.p.e.posX < 0x62))
          NO_BUSCA();
        else { *est = 0x05; puertas[5].estaFija = 0; puertas[6].estaFija = 0; }
      }
      return;
    }
    if (*est == 0x05) {
      c->aDondeVa = 5;
      logica.mascaraPuertas = 0xdf;
      if (G->e.posX < 0x60) *est = 0x0c;
      ia_si_ha_llegado_avanza(c);
      return;
    }
    if (*est == 0x06) { c->aDondeVa = 0; ia_si_ha_llegado_avanza(c); }
    if (*est == 0x0b) { if (!frases_mostrando()) m->estaMuerto = 1; return; }
    if (*est == 0x07) {
      if (logica.dia == 5 && motor.numPantalla == 0x22) { c->aDondeHaLlegado = 1; *est = 0x0b; frases_muestra_ya(0x1f); }
      return;
    }
    return;
  }
  if (logica.momentoDia == PRIMA) { *est = 0x09; c->aDondeVa = 0; return; }
  if (c->aDondeHaLlegado == 2) {
    *est = 0x00;
    p->mascaraObjetos = 0;
    if (p->objetos & LLAVE3) {
      p->objetos &= 0xfd;
      Objeto *o = &objetos[6];
      o->seHaCogido = o->seEstaCogiendo = 0; o->personaje = 0;
      o->e.posX = 0x35; o->e.posY = 0x35; o->e.altura = 0x13; o->e.orientacion = DERECHA;
    }
  }
  if (*est == 0) {
    if (ia_esta_cerca(c, G)) {
      if (c->aDondeVa == 3) {
        if (!(m->estado2 & 0x80)) { if (G->e.posY < 0x38) { m->estado2 |= 0x80; frases_muestra_ya(0x33); } }
        else if (!(m->estado2 & 0x40) && logica.dia == 2 && !frases_mostrando()) { m->estado2 |= 0x40; frases_muestra(0x34); }
        return;
      }
      ia_descarta(c);
      if (!plat_held(IN_UP)) NO_BUSCA(); else c->aDondeVa = 3;
    } else c->aDondeVa = 2;
    return;
  }
  if (logica.momentoDia == TERCIA) {
    if (*est == 0x09 && logica.dia == 5) {
      c->aDondeVa = 8;
      if (c->aDondeHaLlegado == 8 && SEVERINO->ia.aDondeHaLlegado == 2) {
        SEVERINO->estaVivo = 0;
        SEVERINO->ia.p.e.posX = SEVERINO->ia.p.e.posY = SEVERINO->ia.p.e.altura = 0;
        *est = 0x0a;
      }
      return;
    }
    *est = 0x0a;
    c->aDondeVa = 2;
  }
}

/* ------------------------------------------------------------------ the Abbot */
#define JORGE ((Jorge *)logica.personajes[6])

/* the monks that must be in the church / refectory for each day (bit i: character i) */
static const int monjesIglesiaEnPrima[7] = { 0, 0x36, 0x26, 0x26, 0xa6, 0x02, 0x02 };
static const int frasesIglesiaEnPrima[7] = { 0, 0x15, 0x18, 0x1a, 0, 0, 0x17 };
static const int monjesEnRefectorio[7] = { 0, 0x32, 0x22, 0x22, 0x02, 0x02, 0 };
static const int monjesIglesiaEnVisperas[7] = { 0x36, 0x36, 0x26, 0xa6, 0, 0x02, 0 };

static void recrimina(Abad *a) {
  if (a->ia.p.estado < 0x80) {
    ia_descarta(&a->ia);
    frases_muestra_ya(0x08);
    marcador_decrementa_obsequium(2);
    a->ia.p.estado += 0x80;
    NO_BUSCA();
  }
}

static void espera_acto(Abad *a) {
  PersonajeIA *c = &a->ia;
  if (c->aDondeHaLlegado != c->aDondeVa) { a->contador = 0; return; }
  if (a->lleganLosMonjes) return;
  if (a->guillermoBienColocado >= 1) {
    if (a->contador >= 0x32) { a->contador = 0; frases_muestra(0x06); marcador_decrementa_obsequium(2); return; }
    if (!frases_mostrando()) {
      if (a->guillermoBienColocado == 2) {
        if (++a->contador >= 0x1e) { a->contador = 0; frases_muestra(0x2d); marcador_decrementa_obsequium(2); }
        return;
      }
      frases_muestra(a->numFrase);
      logica.avanzarMomentoDia = 1;
    }
    if (logica.avanzarMomentoDia && a->guillermoBienColocado == 2) {
      a->contador = 0;
      logica.avanzarMomentoDia = 0;
      frases_muestra_ya(0x2d);
      marcador_decrementa_obsequium(2);
    }
  } else if (a->contador >= 0xc8) { a->ia.p.estado = 0x0b; logica.avanzarMomentoDia = 1; }
  else a->contador++;
}

static void pos_guillermo(Abad *a, int x, int y, int ori) {
  a->guillermoBienColocado = 0;
  if (G->e.altura >= 0x0b) return;
  int dif = (G->e.posX ^ x) | (G->e.posY ^ y);
  if (dif >= 0x10) return;
  a->guillermoBienColocado = 2;
  if (dif) return;
  if (G->e.orientacion == ori) a->guillermoBienColocado = 1;
}

static int llegados(int mascara, int y) {             /* the OR (y = 0) or AND of the monks' aDondeHaLlegado */
  int r = y ? 1 : 0;
  for (int i = 1; i < NUM_PERSONAJES; i++)
    if (mascara & (1 << i)) {
      int v = ((PersonajeIA *)logica.personajes[i])->aDondeHaLlegado;
      if (y) r &= v; else r |= v;
    }
  return r;
}

static void monjes_visperas(Abad *a, int dia) {
  if (dia == 5) {
    if (MALAQUIAS->estaMuerto >= 1) { a->numFrase = 0x20; a->lleganLosMonjes = 0; }
    else a->lleganLosMonjes = 1;
    return;
  }
  if (monjesIglesiaEnVisperas[dia - 1]) a->lleganLosMonjes = llegados(monjesIglesiaEnVisperas[dia - 1], 0);
}

static void monjes_prima(Abad *a, int dia) {
  if (frasesIglesiaEnPrima[dia - 1]) a->numFrase = frasesIglesiaEnPrima[dia - 1];
  if (monjesIglesiaEnPrima[dia - 1]) a->lleganLosMonjes = llegados(monjesIglesiaEnPrima[dia - 1], 0);
}

static void monjes_refectorio(Abad *a, int dia) {
  a->lleganLosMonjes = 1;
  if (monjesEnRefectorio[dia - 1]) a->lleganLosMonjes = llegados(monjesEnRefectorio[dia - 1], 1) ^ 1;
}

static void pasea(Abad *a) {
  PersonajeIA *c = &a->ia;
  if (MALAQUIAS->ia.aDondeVa == POS_ABAD || BERENGARIO->ia.aDondeVa == POS_ABAD || BERNARDO->ia.aDondeVa == POS_ABAD) {
    if (c->aDondeHaLlegado == c->aDondeVa) NO_BUSCA();
    else { c->aDondeVa = 2; if (BERNARDO->ia.p.objetos & PERGAMINO) c->aDondeVa = 3; }
  } else {
    if (c->p.objetos & PERGAMINO) c->aDondeVa = 2;
    if (c->aDondeHaLlegado == c->aDondeVa) c->aDondeVa = (logica.numeroAleatorio & 3) + 2;
  }
}

static void frase_tercia(Abad *a) {
  int *est = &a->ia.p.estado;
  if (*est == 0x0e) { frases_muestra(0x14); *est = 0x11; }
  if (*est == 0x11 && !frases_mostrando()) { *est = 0x12; a->contador = 0; }
  if (*est == 0x12) { *est = 0x0f; a->ia.aDondeVa = 0; frases_muestra(a->numFrase); return; }
  if (*est == 0x0f) {
    if (!frases_mostrando()) *est = 0x10;
    else if (!ia_esta_cerca(&a->ia, G)) { *est = 0x12; recrimina(a); }
  }
}

static void avisa_o_pasea(Abad *a) {
  if (a->ia.p.estado == 0x10) pasea(a);
  else if (logica.momentoDia == TERCIA) frase_tercia(a);
}

void abad_piensa(PersonajeIA *c) {
  Abad *a = (Abad *)c;
  Personaje *p = &c->p;
  int *est = &p->estado;
  if (G->e.posX < 0x60 && (logica.dia == 1 || logica.momentoDia == PRIMA)) *est = 0x0b;
  if (logica.momentoDia >= PRIMA && G->e.altura >= 0x16) { c->aDondeVa = 9; *est = 0x0b; return; }
  if (*est == 0x0b) {                                  /* Guillermo is thrown out of the abbey */
    c->aDondeVa = POS_GUILLERMO;
    if (ia_esta_cerca(c, G) && !logica.haFracasado && !frases_mostrando()) { frases_muestra(0x0e); logica.haFracasado = 1; }
    return;
  }
  if (motor.numPantalla == 0x0d && logica.opcionPersonajeCamara == 0) {
    if (ia_esta_cerca(c, G)) { c->aDondeVa = POS_GUILLERMO; frases_muestra(0x29); *est = 0x0b; }
    else c->aDondeVa = 2;
    return;
  }
  if (c->aDondeHaLlegado == c->aDondeVa && c->aDondeHaLlegado == 2 && (p->objetos & PERGAMINO)) {
    logica.pergaminoGuardado = 1;
    p->mascaraObjetos = 0;
    logica_deja_objeto(p);
    logica.cntMovimiento = 0;
    if (*est == 0x15 && !(p->objetos & PERGAMINO)) { *est = 0x10; logica.avanzarMomentoDia = 1; return; }
  }
  if (*est == 0x15) { c->aDondeVa = 2; return; }
  if (*est >= 0x80) {
    if (!frases_mostrando()) *est &= 0x7f;
    else { c->aDondeVa = POS_GUILLERMO; return; }
  }
  if (logica.momentoDia == VISPERAS) {
    *est = 0x05; pos_guillermo(a, 0x84, 0x4b, ABAJO); c->aDondeVa = 0; a->numFrase = 0x17;
    monjes_visperas(a, logica.dia); espera_acto(a); return;
  }
  if (logica.momentoDia == PRIMA) {
    *est = 0x0e; pos_guillermo(a, 0x84, 0x4b, ABAJO); c->aDondeVa = 0; a->numFrase = 0x17;
    monjes_prima(a, logica.dia); espera_acto(a); return;
  }
  if (logica.momentoDia == SEXTA) {
    *est = 0x10; pos_guillermo(a, 0x38, 0x39, ABAJO); c->aDondeVa = 1; a->numFrase = 0x19;
    monjes_refectorio(a, logica.dia); espera_acto(a); return;
  }
  if (logica.momentoDia == COMPLETAS && *est == 0x05) {
    *est = 0x06;
    if (motor.numPantalla == 0x22) frases_muestra(0x0d);
    return;
  }
  if (a->guillermoHaCogidoElPergamino) {
    c->aDondeVa = POS_GUILLERMO;
    if (p->objetos & PERGAMINO) { *est = 0x15; c->aDondeHaLlegado = POS_GUILLERMO; a->guillermoHaCogidoElPergamino = 0; return; }
    if (ia_esta_cerca(c, G)) {
      if (a->contador >= 0xc8) { a->contador = 0; frases_muestra(0x05); marcador_decrementa_obsequium(2); }
      a->contador++;
    } else a->contador = 0xc9;
    return;
  }
  if (logica.momentoDia == COMPLETAS) {               /* to the cells */
    if (*est == 0x06) { if (!frases_mostrando()) { a->contador = 0; c->aDondeVa = 5; ia_si_ha_llegado_avanza(c); } return; }
    if (*est == 0x07) {
      if (motor.numPantalla == 0x3e) *est = 0x09;
      else if (ia_esta_cerca(c, G)) { *est = 0x08; frases_muestra(0x10); }
      else if (++a->contador >= 0x32) *est = 0x08;
      return;
    }
    if (*est == 0x08) {
      if (motor.numPantalla == 0x3e) *est = 0x09;
      else {
        if (++a->contador >= 0x32) a->contador = 0x32;
        if (ia_esta_cerca(c, G)) {
          if (a->contador == 0x32) { a->contador = 0; frases_muestra(0x10); marcador_decrementa_obsequium(2); }
        } else c->aDondeVa = POS_GUILLERMO;
      }
      return;
    }
    if (*est == 0x09) {
      if (motor.numPantalla == 0x3e) { c->aDondeVa = 6; ia_si_ha_llegado_avanza(c); }
      else { ia_descarta(c); *est = 0x08; c->aDondeVa = POS_GUILLERMO; }
      return;
    }
    if (*est == 0x0a) { logica.avanzarMomentoDia = 1; logica.mascaraPuertas &= 0xf7; }
    return;
  }
  if (logica.momentoDia == NOCHE) {                    /* he checks that Guillermo stays in his cell */
    c->aDondeVa = 2;
    if (*est == 0x0a && c->aDondeHaLlegado == 2) { a->contador = 0; *est = 0x0c; }
    if (*est == 0x0c) {
      if (G->e.posX >= 0x60 && (++a->contador >= 0xfa || (logica.dia == 5 && (G->objetos & LLAVE1)))) *est = 0x0d;
      return;
    }
    if (*est == 0x0d) {
      if (G->e.posX < 0x60 || motor.numPantalla == 0x3e) { *est = 0x0c; a->contador = 0x32; }
      else { if (ia_esta_cerca(c, G)) *est = 0x0b; c->aDondeVa = POS_GUILLERMO; }
    }
    return;
  }
  switch (logica.dia) {
  case 1:
    if (logica.momentoDia != NONA) return;
    if (*est == 0x04) { c->aDondeVa = 2; if (c->aDondeHaLlegado == 2) logica.avanzarMomentoDia = 1; return; }
    if (*est == 0x00) {                                /* the welcome */
      if (ia_esta_cerca(c, G)) { frases_muestra(0x01); *est = 0x01; c->aDondeVa = POS_GUILLERMO; }
      else c->aDondeVa = 3;
      return;
    }
    if (!ia_esta_cerca(c, G)) { recrimina(a); c->aDondeVa = POS_GUILLERMO; return; }
    if (*est == 0x01) {
      if (c->aDondeVa == 4 && !frases_mostrando()) *est = 0x02;
      else if (!frases_mostrando()) { frases_muestra(0x02); c->aDondeVa = 4; }
    }
    if (*est == 0x02) { c->aDondeVa = 4; if (c->aDondeHaLlegado == 4 && !frases_mostrando()) *est = 0x03; }
    if (*est == 0x03) {
      if (c->aDondeVa == 5 && !frases_mostrando()) *est = 0x1f;
      else if (!frases_mostrando()) { frases_muestra(0x03); c->aDondeVa = 5; }
    }
    if (*est == 0x1f) { c->aDondeVa = 5; if (c->aDondeHaLlegado == 5 && !frases_mostrando()) { *est = 0x04; frases_muestra(0x07); } }
    return;
  case 2: a->numFrase = 0x16; avisa_o_pasea(a); return;
  case 3:
    if (*est == 0x10 && logica.momentoDia == TERCIA) {
      if (ia_esta_cerca(c, G)) c->aDondeVa = 7;
      else {
        if (JORGE->ia.p.estado >= 0x1e) { JORGE->ia.p.estado--; return; }
        logica.avanzarMomentoDia = 0;
        recrimina(a);
      }
    } else { a->numFrase = 0x30; avisa_o_pasea(a); }
    return;
  case 4: a->numFrase = 0x11; avisa_o_pasea(a); return;
  case 5:
    if (logica.momentoDia == NONA) {                   /* Severino's door */
      if (c->aDondeHaLlegado == 8) {
        if (a->contador == 0) plat_sound(SFX_AVISO_ID);
        if (++a->contador >= 0x1e) { *est = 0x10; frases_muestra(0x1c); logica.avanzarMomentoDia = 1; }
      } else if (c->aDondeVa == 8 || *est == 0x13) {
        a->contador = 0;
        if (*est == 0x13) { if (ia_esta_cerca(c, G)) c->aDondeVa = 8; else recrimina(a); }
        else if (!frases_mostrando()) *est = 0x13;
      } else { frases_muestra_ya(0x1b); c->aDondeVa = 8; }
    } else { a->numFrase = 0x1d; avisa_o_pasea(a); }
    return;
  case 6: a->numFrase = 0x1e; avisa_o_pasea(a); return;
  case 7:
    a->numFrase = 0x25;
    if (logica.momentoDia == TERCIA) logica.haFracasado = 1;
    avisa_o_pasea(a);
    return;
  }
}
