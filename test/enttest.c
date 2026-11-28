/*
 * ABADIA47 PC test of the doors and objects (engine/entidades.c). (C) 2026 Victor Valdes - MIT (LICENSE.MIT)
 *
 * No data of the game: an empty, flat abbey (the game's memory all zeros, the floors' height lists empty). Guillermo
 * opens the door to the church (he may), it swings, closes when he goes; the abbot's door stays shut until he has key
 * 1; a character standing where a door swings stops it; he picks up the gloves and leaves them again.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cpc.h"
#include "generador.h"
#include "motor.h"
#include "personaje.h"
#include "entidades.h"
#include "logica.h"
#include "juego.h"
#include "plat.h"

static int fails, sonido = -1, boton;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL: " __VA_ARGS__); printf("\n"); fails++; } } while (0)

/* engine/plat.h */
int  plat_held(int in) { return in == IN_BUTTON1 && boton; }
int  plat_pressed(int in) { (void)in; return 0; }
void plat_input_update(void) {}
void plat_zoom(void) {}
void plat_music(int t) { (void)t; }
void plat_sound_off(void) {}
int  plat_pausa(const char *e) { (void)e; return PAUSA_SEGUIR; }
int  plat_save(const void *b, int n) { (void)b; (void)n; return 0; }
int  plat_load(void *b, int n) { (void)b; (void)n; return -1; }
uint32_t plat_ms(void) { return 0; }
void plat_sound(int e) { if (e != SND_PASOS) sonido = e; }
int  plat_sleep(int ms) { (void)ms; return 0; }

static Sprite spr[MAX_SPRITES];
static Personaje g;
static Personaje *pers[1] = { &g };

static int rej(int x, int y) { Rejilla *r = &motor.rejilla; return r->bufAlturas[y - r->minPosY][x - r->minPosX]; }

static void en(int x, int y, int h, int ori) {         /* Guillermo there, the camera with him */
  pers_marca(&g, &motor.rejilla, 0);
  g.e.posX = x; g.e.posY = y; g.e.altura = h; g.e.orientacion = ori;
  if (motor_cambio_pantalla(&g.e, 1)) { ent_actualiza_puertas(); ent_actualiza_objetos(); }
  pers_marca(&g, &motor.rejilla, g.valorPosicion);
}

static void frame(void) { ent_coger_dejar(pers, 1, boton); ent_abrir_cerrar(pers, 1); }

int main(void) {
  uint8_t *roms = calloc(1, 0x24000);
  if (!roms || cpc_init() || sprites_init() || motor_init(roms)) { printf("no memory\n"); return 1; }
  abadia_roms = roms;
  logica.mascaraPuertas = 0xef;
  personajes[GUILLERMO] = &g;
  roms[0x18a00] = roms[0x18f00] = roms[0x19080] = 0xff;   /* no heights: flat floors */
  for (int i = 0; i < MAX_SPRITES; i++) motor.sprites[i] = &spr[i];
  motor.numSprites = MAX_SPRITES;
  pers_init(&g, &spr[0], ANIM_GUILLERMO, 8);
  g.objetos = GAFAS;
  g.mascaraObjetos = LIBRO | GUANTES | GAFAS | PERGAMINO | LLAVE1 | LLAVE2;
  g.permisosPuertas = 0x08;
  ent_init(&spr[SPR_PUERTAS], &spr[SPR_OBJETOS], &g);

  /* 1. the door to the church (id 0x08, facing +y, opens inwards), at 0x9e,0x28 */
  Puerta *p = &puertas[3];
  en(0x90, 0x20, 0, DERECHA);
  CHECK(spr[SPR_PUERTAS + 3].esVisible, "the church door is not seen from its room");
  CHECK(rej(0x9e, 0x28) == 0x0f && rej(0x9e, 0x29) == 0x0f && rej(0x9e, 0x2a) == 0x0f, "the shut door is not marked");
  frame();
  CHECK(!p->estaAbierta, "the church door opened with nobody near");
  en(0x9d, 0x27, 0, ARRIBA);
  frame();
  CHECK(p->estaAbierta && p->e.orientacion == IZQUIERDA && sonido == SND_ABRIR, "the church door did not open");
  CHECK(rej(0x9c, 0x28) == 0x0f && rej(0x9d, 0x28) == 0x0f && rej(0x9e, 0x28) == 0x0f, "the open door is not marked");
  CHECK(rej(0x9e, 0x29) == 0x02 && rej(0x9e, 0x2a) == 0x02, "where the door was is not floor again");
  CHECK(spr[SPR_PUERTAS + 3].haCambiado, "the door's sprite is not redrawn");
  sprites_mezcla(motor.sprites, motor.numSprites);
  CHECK(!spr[SPR_PUERTAS + 3].haCambiado, "the mixer did not draw the door");
  en(0x94, 0x24, 0, DERECHA);
  frame();
  CHECK(!p->estaAbierta && p->e.orientacion == ARRIBA && sonido == SND_CERRAR, "the church door did not close");

  /* 2. a character where it swings (0x9c,0x28 when it opens): it stays shut */
  en(0x9d, 0x27, 0, ARRIBA);
  motor.rejilla.bufAlturas[0x28 - motor.rejilla.minPosY][0x9c - motor.rejilla.minPosX] |= 0x20;
  sonido = -1;
  frame();
  CHECK(!p->estaAbierta && p->e.orientacion == ARRIBA && sonido == -1, "the door swung through a character");
  CHECK(rej(0x9e, 0x29) == 0x0f, "the stopped door is not marked shut");

  /* 3. the abbot's door (id 0x01): only with key 1 */
  en(0x61, 0x37, 2, DERECHA);
  frame();
  CHECK(!puertas[0].estaAbierta, "the abbot's door opened without the key");
  g.objetos |= LLAVE1;
  frame();
  CHECK(g.permisosPuertas & 0x01, "key 1 gives no permission for the abbot's door");
  frame();
  CHECK(puertas[0].estaAbierta, "the abbot's door did not open with key 1");
  g.objetos &= ~LLAVE1;

  /* 4. the fixed doors never move */
  en(0x61, 0x76, 0, DERECHA);
  for (int i = 0; i < 3; i++) frame();
  CHECK(puertas[5].estaAbierta && puertas[6].estaAbierta && puertas[5].e.orientacion == IZQUIERDA, "a fixed door moved");

  /* 5. the gloves at 0x6b,0x55 height 6: picked up from 2 positions away, facing them */
  en(0x69, 0x55, 6, ABAJO);
  frame();
  CHECK(!(g.objetos & GUANTES), "the gloves were picked up from the side");
  en(0x69, 0x55, 6, DERECHA);
  frame();
  CHECK((g.objetos & GUANTES) && objetos[1].seHaCogido && objetos[1].personaje == &g && sonido == SND_COGER,
        "the gloves were not picked up");
  CHECK(g.contadorObjetos == 0x10, "no wait after picking up");

  /* 6. ... left again (the button), only once the wait is over: on the floor 2 positions ahead */
  boton = 1;
  frame();
  CHECK(g.objetos & GUANTES, "the gloves were left at once");
  for (int i = 0; i < 0x10 && (g.objetos & GUANTES); i++) frame();
  CHECK(!(g.objetos & GUANTES) && !objetos[1].seHaCogido && sonido == SND_DEJAR, "the gloves were not left");
  CHECK(objetos[1].e.posX == 0x6b && objetos[1].e.posY == 0x55 && objetos[1].e.altura == 0, "left in the wrong place");
  CHECK(objetos[1].e.orientacion == IZQUIERDA, "the object's orientation");
  CHECK(g.objetos == GAFAS, "Guillermo lost the glasses");
  boton = 0;

  sprites_free(); gen_free(); cpc_free(); free(roms);
  printf(fails ? "%d failed\n" : "doors and objects: all passed\n", fails);
  return fails != 0;
}
