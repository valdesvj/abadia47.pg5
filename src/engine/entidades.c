/*
 * ABADIA47 - the doors and the objects. See entidades.h.
 * C translation of VIGASOCO's Abadia driver (Puerta.cpp, Objeto.cpp, Logica's iniciaPuertas/iniciaObjetos) by Manuel
 * Abadia, (c) 2003-2005 the VIGASOCO Project Team - VIGASOCO's licence (LICENSE), credits in NOTICE.
 *
 * The starting data are read where the game keeps them (VIGASOCO had copies):
 *   0x2fe4  the doors, 5 bytes: orientation; bit 7 fixed, bit 6 open, bit 5 opens inwards, bits 0-4 its
 *           identifier; x; y; height (0xff ends)
 *   0x3008  the objects, 5 bytes: bit 7 carried by Guillermo; orientation; x; y; height
 *   0x2dd9  the doors each character may open: 3 bytes a character (the doors' bits, its data's address)
 * The door's graphics are the Amstrad's at 0xaa49 (mirrored +0xc000); the objects' at the addresses below.
 */
#include "plat.h"
#include "musica.h"
#include "entidades.h"

Puerta puertas[NUM_PUERTAS];
Objeto objetos[NUM_OBJETOS];

static const int despOrientacion[4][12] = {
  { +2,  0,  0, -1, -1, -34, +1, +1, 0, 0, +1,  0 },
  {  0, -4, -1, -1, -1, -42,  0,  0, 0, 0,  0, -1 },
  { -2,  0, -1,  0, -5, -42,  0, +1, 0, 0, -1,  0 },
  {  0, +4,  0,  0, -5, -34, +1,  0, +1, +1, 0, +1 },
};
static const int gfxObjetos[NUM_OBJETOS] = { 0x88f0, 0x9fb0, 0x9f80, 0xa010, 0x9fe0, 0x9fe0, 0x9fe0, 0x88c0 };

int ent_permisos_iniciales(uint8_t *roms, int personaje) {
  return (personaje >= 0 && personaje < 6) ? roms[0x2dd9 + 3 * personaje] : 0x1f;   /* Jorge, Bernardo: 0x1f */
}

void ent_init(uint8_t *roms, Sprite *sp, Sprite *so, Personaje *guillermo) {
  for (int i = 0; i < NUM_PUERTAS; i++) {
    const uint8_t *d = roms + 0x2fe4 + 5 * i;
    Puerta *p = &puertas[i];
    *p = (Puerta){ 0 };
    p->e.sprite = &sp[i];
    sp[i].ancho = sp[i].oldAncho = 0x06;
    sp[i].alto = sp[i].oldAlto = 0x28;
    p->e.orientacion = d[0] & 3;
    p->identificador = d[1] & 0x1f;
    p->estaFija = d[1] >> 7 & 1;
    p->estaAbierta = d[1] >> 6 & 1;
    p->haciaDentro = d[1] >> 5 & 1;
    p->e.posX = d[2]; p->e.posY = d[3]; p->e.altura = d[4];
  }
  for (int i = 0; i < NUM_OBJETOS; i++) {
    const uint8_t *d = roms + 0x3008 + 5 * i;
    Objeto *o = &objetos[i];
    *o = (Objeto){ 0 };
    o->e.sprite = &so[i];
    so[i].ancho = so[i].oldAncho = 0x04;
    so[i].alto = so[i].oldAlto = 0x0c;
    so[i].despGfx = gfxObjetos[i];
    o->e.orientacion = d[1] & 3;
    o->e.posX = d[2]; o->e.posY = d[3]; o->e.altura = d[4];
    if (d[0] & 0x80) { o->seHaCogido = 1; o->personaje = guillermo; }
  }
}

/* ------------------------------------------------------------------ doors */
void puerta_marca(Puerta *p, int valor) {
  int x, y;
  if (!rejilla_central(&motor.rejilla, &p->e, &x, &y)) return;
  for (int i = 0; i < 3; i++) {
    if (x >= 0 && x < 24 && y >= 0 && y < 24) motor.rejilla.bufAlturas[y][x] = (uint8_t)valor;
    x += despOrientacion[p->e.orientacion][10];
    y += despOrientacion[p->e.orientacion][11];
  }
}

void puerta_visible(Puerta *p, int px, int py, int prof) {
  Sprite *s = p->e.sprite;
  sprite_prepara_cambio(s);
  int oe = motor_orientacion_camara(ARRIBA), op = motor_orientacion_camara(p->e.orientacion);
  s->posXLocal += despOrientacion[oe][2];
  s->posYLocal += despOrientacion[oe][3];
  s->posXPant = px + despOrientacion[oe][0] + despOrientacion[op][4];
  s->posYPant = py + despOrientacion[oe][1] + despOrientacion[op][5];
  s->profundidad = prof + despOrientacion[op][6];
  s->haCambiado = motor.hayQueRedibujar | p->hayQueRedibujar;
  s->esVisible = 1;
  s->despGfx = 0xaa49 + 0xc000 * despOrientacion[op][7];
  s->posXLocal += despOrientacion[op][8];
  s->posYLocal += despOrientacion[op][9];
  puerta_marca(p, 0x0f);
}

static int abre_cierra(Puerta *p, int abrir) {
  if (abrir ? p->estaAbierta : !p->estaAbierta) return 1;
  p->estaAbierta = abrir;
  p->hayQueRedibujar = 1;
  puerta_marca(p, p->e.altura);
  int dif = abrir ? 1 : -1;
  p->e.orientacion = (p->haciaDentro ? p->e.orientacion - dif : p->e.orientacion + dif) & 3;
  int x, y;
  if (rejilla_central(&motor.rejilla, &p->e, &x, &y)) {
    x += 2 * despOrientacion[p->e.orientacion][10];
    y += 2 * despOrientacion[p->e.orientacion][11];
    if (x < 0 || x >= 24 || y < 0 || y >= 24 || (motor.rejilla.bufAlturas[y][x] & 0xf0) == 0) {
      plat_sound(abrir ? SFX_ABRIR : SFX_CERRAR);
      return 1;
    }
    p->estaAbierta = !abrir;                          /* someone in the way: it stays */
    p->hayQueRedibujar = 0;
    p->e.orientacion = (p->haciaDentro ? p->e.orientacion + dif : p->e.orientacion - dif) & 3;
    puerta_marca(p, p->e.altura);
  }
  return 1;
}

static int puede_abrir(Puerta *p, Personaje *c) {
  int dx = c->e.posX - (p->e.posX - 1), dy = c->e.posY - (p->e.posY - 1);
  if (dx < 0 || dx >= 4 || dy < 0 || dy >= 4) return 0;
  return abre_cierra(p, 1);
}

void puertas_comprueba(Personaje **pers, int n, int mascaraPuertas) {
  for (int i = 0; i < NUM_PUERTAS; i++) {
    Puerta *p = &puertas[i];
    p->hayQueRedibujar = 0;
    if (!p->estaFija) {
      int mascara = (mascaraPuertas | 0x10) & p->identificador, abierta = 0;
      for (int k = 0; k < n && !abierta; k++)
        if (pers[k] && (pers[k]->permisosPuertas & mascara) && puede_abrir(p, pers[k])) abierta = 1;
      if (!abierta) abre_cierra(p, 0);
    }
    int px, py, prof = motor_coord_camara(&p->e, &px, &py);
    if (prof != -1) puerta_visible(p, px, py, prof);
    else p->e.sprite->esVisible = 0;
  }
}

/* ------------------------------------------------------------------ objects */
void objeto_visible(Objeto *o, int px, int py, int prof) {
  if (o->seHaCogido) return;
  Sprite *s = o->e.sprite;
  s->haCambiado = 1; s->esVisible = 1; s->profundidad = prof;
  s->posXPant = px - 2; s->posYPant = py - 8;
}

int objeto_cogido_por(Objeto *o, Personaje *p, int mascara) {
  if (o->seEstaCogiendo) return 0;
  int x = o->e.posX, y = o->e.posY, h = o->e.altura;
  if (o->seHaCogido) {
    if (!p->puedeQuitarObjetos || !o->personaje) return 0;
    x = o->personaje->e.posX; y = o->personaje->e.posY; h = o->personaje->e.altura;
  }
  int dh = h - p->e.altura;
  if (dh < 0 || dh >= 5) return 0;
  if (x != p->e.posX + 2 * tablaDespOri[p->e.orientacion][0]) return 0;
  if (y != p->e.posY + 2 * tablaDespOri[p->e.orientacion][1]) return 0;
  if (o->seHaCogido) o->personaje->objetos ^= mascara;
  if (o->e.sprite->esVisible) { o->e.sprite->haCambiado = 1; o->e.sprite->desaparece = 1; }
  o->personaje = p;
  o->seHaCogido = o->seEstaCogiendo = 1;
  p->contadorObjetos = 0x10;
  p->objetos |= mascara;
  return 1;
}

void objeto_deja(Objeto *o, Personaje *p, int mascara, int x, int y, int altura) {
  o->e.posX = x; o->e.posY = y; o->e.altura = altura;
  o->e.orientacion = p->e.orientacion ^ 2;
  o->seHaCogido = 0;
  o->personaje = 0;
  p->contadorObjetos = 0x10;
  p->objetos &= ~mascara;
  int px, py, prof = motor_coord_camara(&o->e, &px, &py);
  if (prof != -1) objeto_visible(o, px, py, prof);
  else o->e.sprite->esVisible = 0;
  o->e.sprite->oldPosXPant = o->e.sprite->posXPant;
  o->e.sprite->oldPosYPant = o->e.sprite->posYPant;
}

void ent_actualiza_pantalla(void) {
  for (int i = 0; i < NUM_PUERTAS; i++) {
    int px, py, prof = motor_coord_camara(&puertas[i].e, &px, &py);
    if (prof != -1) puerta_visible(&puertas[i], px, py, prof);
    else puertas[i].e.sprite->esVisible = 0;
  }
  for (int i = 0; i < NUM_OBJETOS; i++) {
    int px, py, prof = motor_coord_camara(&objetos[i].e, &px, &py);
    if (prof != -1) objeto_visible(&objetos[i], px, py, prof);
    else objetos[i].e.sprite->esVisible = 0;
  }
}
