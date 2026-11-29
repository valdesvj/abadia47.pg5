/*
 * ABADIA47 - the doors and the objects.
 * C translation of VIGASOCO's Abadia driver (Puerta, Objeto) by Manuel Abadia - VIGASOCO's licence (LICENSE).
 */
#ifndef ABADIA_ENTIDADES_H
#define ABADIA_ENTIDADES_H
#include "motor.h"
#include "personaje.h"

#define NUM_PUERTAS 7
#define NUM_OBJETOS 8

typedef struct {
  Entidad e;
  int identificador, estaAbierta, estaFija, haciaDentro, hayQueRedibujar;
} Puerta;

typedef struct {
  Entidad e;
  int seEstaCogiendo, seHaCogido;
  Personaje *personaje;
} Objeto;

extern Puerta puertas[NUM_PUERTAS];
extern Objeto objetos[NUM_OBJETOS];

/* the doors and objects as the game starts them: their data in the game's memory (0x2fe4, 0x3008) */
void ent_init(uint8_t *roms, Sprite *sprPuertas, Sprite *sprObjetos, Personaje *guillermo);
void puerta_visible(Puerta *p, int posXPant, int posYPant, int prof);
void puerta_marca(Puerta *p, int valor);
void puertas_comprueba(Personaje **pers, int n, int mascaraPuertas);   /* each frame: open, close, draw */
void objeto_visible(Objeto *o, int posXPant, int posYPant, int prof);
int  objeto_cogido_por(Objeto *o, Personaje *p, int mascara);
void objeto_deja(Objeto *o, Personaje *p, int mascara, int x, int y, int altura);
void ent_actualiza_pantalla(void);    /* the room changed: which doors and objects the camera sees */

/* the doors each character may open, from the game's memory (0x2dd9) */
int  ent_permisos_iniciales(uint8_t *roms, int personaje);

#endif
