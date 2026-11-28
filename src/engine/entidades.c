/*
 * ABADIA47 - the doors and the objects. See entidades.h.
 * C translation of VIGASOCO's Abadia driver (Puerta.cpp, Objeto.cpp, Personaje::puedeDejarObjeto,
 * MotorGrafico::actualizaPuertas/actualizaObjetos, Logica::iniciaPuertas/iniciaObjetos/compruebaCogerDejarObjetos/
 * compruebaAbrirCerrarPuertas/dejaObjeto) by Manuel Abadia, (c) 2003-2005 the VIGASOCO Project Team - VIGASOCO's licence
 * (LICENSE), credits in NOTICE. The Amstrad's graphics: the driver's original CPC addresses in the game's memory.
 *
 * A door stands on 3 positions of the height grid, marked 0x0f (too high to walk through); it turns a quarter on its
 * hinge when a character allowed through it comes near, unless someone stands where it swings. An object is picked
 * up from 2 positions ahead of a character, and left there (or where the character is, out of the room shown).
 */
#include "plat.h"
#include "entidades.h"
#include "logica.h"
#include "marcador.h"

Puerta puertas[NUM_PUERTAS];
Objeto objetos[NUM_OBJETOS];

/* by orientation: the sprite's offset by the way in (0-3), by the door's turn (4-9), the 3 grid positions (10-11) */
static const int despOrientacion[4][12] = {
  { +2,  0,   0, -1,  -1, -34,  +1,  +1,   0,  0,  +1,  0 },
  {  0, -4,  -1, -1,  -1, -42,   0,   0,   0,  0,   0, -1 },
  { -2,  0,  -1,  0,  -5, -42,   0,  +1,   0,  0,  -1,  0 },
  {  0, +4,   0,  0,  -5, -34,  +1,   0,  +1, +1,   0, +1 },
};

#define GFX_PUERTA 0xaa49          /* 6 x 0x28; mirrored at +0xc000 (juego.c) */
static const int despObjetos[NUM_OBJETOS] = { 0x88f0, 0x9fb0, 0x9f80, 0xa010, 0x9fe0, 0x9fe0, 0x9fe0, 0x88c0 };

/* ------------------------------------------------------------------ the doors */
void puerta_marca(Puerta *p, Rejilla *r, int valor) {
  int x, y;
  if (!rejilla_central(r, &p->e, &x, &y)) return;
  for (int i = 0; i < 3; i++) {
    r->bufAlturas[y][x] = (uint8_t)valor;
    x += despOrientacion[p->e.orientacion][10];
    y += despOrientacion[p->e.orientacion][11];
  }
}

static void puerta_visible(Puerta *p, int px, int py, int prof) {
  Sprite *s = p->e.sprite;
  sprite_prepara_cambio(s);
  int oriEntrada = motor_orientacion_camara(ARRIBA);
  s->posXLocal += despOrientacion[oriEntrada][2];
  s->posYLocal += despOrientacion[oriEntrada][3];
  int ori = motor_orientacion_camara(p->e.orientacion);
  s->posXPant = px + despOrientacion[oriEntrada][0] + despOrientacion[ori][4];
  s->posYPant = py + despOrientacion[oriEntrada][1] + despOrientacion[ori][5];
  s->profundidad = prof + despOrientacion[ori][6];
  s->haCambiado = motor.hayQueRedibujar | p->hayQueRedibujar;
  s->esVisible = 1;
  s->despGfx = GFX_PUERTA + 0xc000 * despOrientacion[ori][7];
  s->posXLocal += despOrientacion[ori][8];
  s->posYLocal += despOrientacion[ori][9];
  puerta_marca(p, &motor.rejilla, 0x0f);
}

static void puerta_actualiza(Puerta *p) {
  int px, py, prof = motor_coord_camara(&p->e, &px, &py);
  if (prof != -1) puerta_visible(p, px, py, prof);
  else p->e.sprite->esVisible = 0;
}

/* opens or closes it; undone if a character stands where it swings */
static int puerta_acciones(Puerta *p, int abrir) {
  if (abrir == p->estaAbierta) return 1;
  p->estaAbierta = abrir;
  p->hayQueRedibujar = 1;
  puerta_marca(p, &motor.rejilla, p->e.altura);       /* the positions it leaves, back to the floor */
  int dif = abrir ? 1 : -1;
  p->e.orientacion = (p->haciaDentro ? p->e.orientacion - dif : p->e.orientacion + dif) & 3;
  int x, y;
  if (rejilla_central(&motor.rejilla, &p->e, &x, &y)) {
    x += 2 * despOrientacion[p->e.orientacion][10];
    y += 2 * despOrientacion[p->e.orientacion][11];
    if ((motor.rejilla.bufAlturas[y][x] & 0xf0) == 0) { plat_sound(abrir ? SND_ABRIR : SND_CERRAR); return 1; }
    p->estaAbierta = !abrir;                           /* someone there: as it was */
    p->hayQueRedibujar = 0;
    p->e.orientacion = (p->haciaDentro ? p->e.orientacion + dif : p->e.orientacion - dif) & 3;
    puerta_marca(p, &motor.rejilla, p->e.altura);
  }
  return 1;
}

static int puerta_puede_abrir(Puerta *p, Personaje *c) {
  int dx = c->e.posX - (p->e.posX - 1);
  if (dx < 0 || dx >= 4) return 0;
  int dy = c->e.posY - (p->e.posY - 1);
  if (dy < 0 || dy >= 4) return 0;
  return puerta_acciones(p, 1);
}

static void puerta_comprueba(Puerta *p, Personaje **pers, int n) {
  if (p->estaFija) return;
  int mascara = (logica.mascaraPuertas | 0x10) & p->identificador;
  for (int i = 0; i < n; i++)
    if ((pers[i]->permisosPuertas & mascara) && puerta_puede_abrir(p, pers[i])) return;
  puerta_acciones(p, 0);                               /* nobody allowed near it: it closes */
}

void ent_actualiza_puertas(void) {
  for (int i = 0; i < NUM_PUERTAS; i++) {
    Sprite *s = puertas[i].e.sprite;
    puerta_actualiza(&puertas[i]);
    s->oldPosXPant = s->posXPant; s->oldPosYPant = s->posYPant;
  }
}

void ent_abrir_cerrar(Personaje **pers, int n) {
  for (int i = 0; i < NUM_PUERTAS; i++) {
    puertas[i].hayQueRedibujar = 0;
    puerta_comprueba(&puertas[i], pers, n);
    puerta_actualiza(&puertas[i]);
  }
}

/* ------------------------------------------------------------------ the objects */
static void objeto_visible(Objeto *o, int px, int py, int prof) {
  if (o->seHaCogido) return;
  Sprite *s = o->e.sprite;
  s->haCambiado = 1; s->esVisible = 1; s->profundidad = prof;
  s->posXPant = px - 2; s->posYPant = py - 8;
}

static void objeto_actualiza(Objeto *o) {
  int px, py, prof = motor_coord_camara(&o->e, &px, &py);
  if (prof != -1) objeto_visible(o, px, py, prof);
  else o->e.sprite->esVisible = 0;
  o->e.sprite->oldPosXPant = o->e.sprite->posXPant;
  o->e.sprite->oldPosYPant = o->e.sprite->posYPant;
}

void ent_actualiza_objetos(void) {
  for (int i = 0; i < NUM_OBJETOS; i++) objeto_actualiza(&objetos[i]);
}

static int objeto_cogido_por(Objeto *o, Personaje *c, int mascara) {
  if (o->seEstaCogiendo) return 0;
  int x = o->e.posX, y = o->e.posY, h = o->e.altura;
  if (o->seHaCogido) {                                 /* taken from whoever has it */
    if (!c->puedeQuitarObjetos) return 0;
    x = o->personaje->e.posX; y = o->personaje->e.posY; h = o->personaje->e.altura;
  }
  int dh = h - c->e.altura;
  if (dh < 0 || dh >= 5) return 0;
  if (x != c->e.posX + 2 * tablaDespOri[c->e.orientacion][0]) return 0;
  if (y != c->e.posY + 2 * tablaDespOri[c->e.orientacion][1]) return 0;
  if (o->seHaCogido) o->personaje->objetos ^= mascara;
  if (o->e.sprite->esVisible) { o->e.sprite->haCambiado = 1; o->e.sprite->desaparece = 1; }
  o->personaje = c;
  o->seHaCogido = 1;
  o->seEstaCogiendo = 1;
  c->contadorObjetos = 0x10;
  c->objetos |= mascara;
  return 1;
}

static void objeto_dejar(Objeto *o, Personaje *c, int mascara, int x, int y, int h) {
  o->e.posX = x; o->e.posY = y; o->e.altura = h;
  o->e.orientacion = c->e.orientacion ^ 2;
  o->seHaCogido = 0;
  o->personaje = 0;
  c->contadorObjetos = 0x10;
  c->objetos &= ~mascara;
  objeto_actualiza(o);                                 /* only this object is drawn again */
}

/* Personaje::puedeDejarObjeto: the first object it has and where it goes; -1 if none can be left now */
static int puede_dejar(Personaje *c, int *x, int *y, int *h) {
  if (--c->contadorObjetos != -1) return -1;           /* still picking up or leaving one */
  c->contadorObjetos++;
  int mascara = 1 << NUM_OBJETOS;
  for (int i = 0; i < NUM_OBJETOS; i++) {
    mascara >>= 1;
    if (!(c->objetos & mascara)) continue;
    *x = c->e.posX + 2 * tablaDespOri[c->e.orientacion][0];
    *y = c->e.posY + 2 * tablaDespOri[c->e.orientacion][1];
    *h = c->e.altura;
    int base = motor_altura_base_planta(c->e.altura), rel = c->e.altura - base, gx, gy, enPantalla = 0;
    Rejilla *r = &motor.rejilla;
    if (base == r->minAltura && rejilla_pos(r, *x, *y, &gx, &gy)) {
      int a = r->bufAlturas[gy][gx];
      if (a & 0xf0) return -1;                         /* a character there */
      a &= 0x0f;
      if (a >= 0x0d || a - rel >= 5) return -1;        /* too high */
      if (a != r->bufAlturas[gy][gx - 1] || a != r->bufAlturas[gy - 1][gx] ||
          a != r->bufAlturas[gy - 1][gx - 1]) return -1;   /* not flat */
      *h = r->minAltura + a;
      enPantalla = 1;
    }
    if (!enPantalla) { *x = c->e.posX; *y = c->e.posY; *h = c->e.altura; }
    return i;
  }
  return -1;
}

/* Logica::compruebaCogerObjetos */
static void coger_objetos(Personaje **pers, int n) {
  for (int i = 0; i < n; i++) {
    Personaje *c = pers[i];
    if (--c->contadorObjetos != -1) return;            /* as VIGASOCO: return, not continue (check it: step 3) */
    c->contadorObjetos++;
    int aCoger = (c->mascaraObjetos ^ c->objetos) & c->mascaraObjetos, mascara = 1 << NUM_OBJETOS;
    for (int j = 0; j < NUM_OBJETOS; j++) {
      mascara >>= 1;
      if ((aCoger & mascara) && objeto_cogido_por(&objetos[j], c, mascara)) break;
    }
  }
}

void logica_deja_objeto(Personaje *c) {
  int x, y, h, k = puede_dejar(c, &x, &y, &h);
  if (k != -1) objeto_dejar(&objetos[k], c, 1 << (NUM_OBJETOS - 1 - k), x, y, h);
}

void ent_coger_dejar(Personaje **pers, int n, int dejar) {
  Personaje *g = pers[GUILLERMO], *adso = n > ADSO ? pers[ADSO] : 0;
  int antesG = g->objetos, antesA = adso ? adso->objetos : 0;
  coger_objetos(pers, n);
  if (dejar) logica_deja_objeto(g);
  /* the keys open doors: Guillermo's 1 and 2 (door bits 0x01, 0x04), Adso's 3 (0x10) */
  g->permisosPuertas |= ((g->objetos & LLAVE1) >> 3) | (g->objetos & LLAVE2);
  if (adso) adso->permisosPuertas = (adso->permisosPuertas & 0xef) | ((adso->objetos & LLAVE3) << 3);
  int dif = g->objetos ^ antesG;
  /* the glasses and the manuscript together: the mirror's number, and the manuscript read */
  if ((dif & (PERGAMINO | GAFAS)) && (g->objetos & (PERGAMINO | GAFAS)) == (PERGAMINO | GAFAS))
    logica_genera_numero_romano();
  if (g->objetos != antesG) {
    plat_sound(g->objetos > antesG ? SND_COGER : SND_DEJAR);
    marcador_dibuja_objetos(g->objetos, dif);
  }
  if (adso && adso->objetos != antesA) plat_sound(SND_COGER);
  for (int i = 0; i < NUM_OBJETOS; i++) objetos[i].seEstaCogiendo = 0;
}

/* ------------------------------------------------------------------ the start (Logica::iniciaPuertas, iniciaObjetos) */
void ent_init(Sprite *sp, Sprite *so, Personaje *guillermo) {
  /* id, orientation, x, y, height, inwards, fixed (fixed doors start open) */
  static const uint8_t ip[NUM_PUERTAS][7] = {
    { 0x01, ABAJO,     0x61, 0x37, 0x02, 1, 0 },      /* the abbot's room */
    { 0x02, IZQUIERDA, 0xb7, 0x1e, 0x02, 1, 0 },      /* the monks' rooms */
    { 0x04, DERECHA,   0x66, 0x5f, 0x02, 0, 0 },      /* Severino's room */
    { 0x08, ARRIBA,    0x9e, 0x28, 0x02, 1, 0 },      /* the rooms to the church */
    { 0x10, ARRIBA,    0x7e, 0x26, 0x02, 0, 0 },      /* the passage behind the kitchen */
    { 0x00, IZQUIERDA, 0x60, 0x76, 0x00, 1, 1 },      /* the two doors to the left of the ground floor */
    { 0x00, IZQUIERDA, 0x60, 0x7b, 0x00, 0, 1 },
  };
  /* orientation, x, y, height */
  static const uint8_t io[NUM_OBJETOS][4] = {
    { ABAJO,   0x34, 0x5e, 0x13 },                    /* the book */
    { DERECHA, 0x6b, 0x55, 0x06 },                    /* the gloves */
    { DERECHA, 0x00, 0x00, 0x00 },                    /* the glasses: Guillermo has them */
    { ABAJO,   0x36, 0x5e, 0x13 },                    /* the manuscript */
    { DERECHA, 0x00, 0x00, 0x00 },                    /* key 1 */
    { DERECHA, 0x00, 0x00, 0x00 },                    /* key 2 */
    { DERECHA, 0x35, 0x35, 0x13 },                    /* key 3 */
    { DERECHA, 0x08, 0x08, 0x02 },                    /* the lamp */
  };
  for (int i = 0; i < NUM_PUERTAS; i++) {
    Puerta *p = &puertas[i];
    *p = (Puerta){ { ip[i][1], ip[i][2], ip[i][3], ip[i][4], &sp[i] }, ip[i][0], ip[i][6], ip[i][5], ip[i][6], 0 };
    sp[i].ancho = sp[i].oldAncho = 0x06;
    sp[i].alto = sp[i].oldAlto = 0x28;
    sp[i].esVisible = 0;
  }
  for (int i = 0; i < NUM_OBJETOS; i++) {
    Objeto *o = &objetos[i];
    *o = (Objeto){ { io[i][0], io[i][1], io[i][2], io[i][3], &so[i] }, 0, 0, 0 };
    so[i].ancho = so[i].oldAncho = 0x04;
    so[i].alto = so[i].oldAlto = 0x0c;
    so[i].despGfx = despObjetos[i];
    so[i].esVisible = 0;
  }
  objetos[2].seHaCogido = 1;
  objetos[2].personaje = guillermo;
}
