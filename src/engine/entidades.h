/*
 * ABADIA47 - the doors and the objects: where they are, how they're seen, opening and closing, picking up and leaving.
 * C translation of VIGASOCO's Abadia driver (Puerta, Objeto, and their parts of MotorGrafico and Logica) by Manuel
 * Abadia - VIGASOCO's licence (LICENSE).
 */
#ifndef ABADIA_ENTIDADES_H
#define ABADIA_ENTIDADES_H
#include "motor.h"
#include "personaje.h"

#define NUM_PUERTAS 7
#define NUM_OBJETOS 8

/* the objects, as bits of Personaje.objetos (Logica.h) */
enum { LIBRO = 0x80, GUANTES = 0x40, GAFAS = 0x20, PERGAMINO = 0x10, LLAVE1 = 0x08, LLAVE2 = 0x04, LLAVE3 = 0x02,
       LAMPARA = 0x01 };

typedef struct Puerta {
  Entidad e;                       /* first: a Puerta is an Entidad */
  int identificador;               /* its bit in the characters' permisosPuertas (0: none, a fixed door) */
  int estaAbierta, haciaDentro, estaFija, hayQueRedibujar;
} Puerta;

typedef struct Objeto {
  Entidad e;                       /* first: an Objeto is an Entidad */
  int seEstaCogiendo, seHaCogido;
  Personaje *personaje;            /* who has it, if picked up */
} Objeto;

extern Puerta puertas[NUM_PUERTAS];
extern Objeto objetos[NUM_OBJETOS];

/* the doors' and objects' sprites (6x0x28 and 4x0x0c) and where they are when the game starts (Logica::inicia) */
void ent_init(Sprite *sprPuertas, Sprite *sprObjetos, Personaje *guillermo);

/* the camera moved to another room: the doors and objects it sees (MotorGrafico::actualizaPuertas, ...Objetos) */
void ent_actualiza_puertas(void);
void ent_actualiza_objetos(void);

void puerta_marca(Puerta *p, Rejilla *r, int valor);    /* its 3 positions on a height grid */

/* each frame (Logica::compruebaCogerDejarObjetos, compruebaAbrirCerrarPuertas); dejar: the player's button */
void ent_coger_dejar(Personaje **pers, int n, int dejar);
void ent_abrir_cerrar(Personaje **pers, int n);

#endif
