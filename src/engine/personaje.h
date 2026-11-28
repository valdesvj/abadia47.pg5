/*
 * ABADIA47 - the characters: position, animation, walking up and down slopes, turning; the characters that think
 * (their movement commands, read bit by bit), the monks' frames, Guillermo.
 * C translation of VIGASOCO's Abadia driver (Personaje, PersonajeConIA, Monje, Guillermo) by Manuel Abadia -
 * VIGASOCO's licence (LICENSE).
 *
 * C "classes": one struct for every character, the virtual methods as function pointers. The fields of each
 * character (Adso, Malaquias, the abbot, ...) are all in it; each uses its own.
 */
#ifndef ABADIA_PERSONAJE_H
#define ABADIA_PERSONAJE_H
#include "motor.h"

typedef struct { int dirGfx, ancho, alto; } Fotograma;   /* a frame: graphics address, width (x4 pixels), height */

enum { GUILLERMO, ADSO, MALAQUIAS, ABAD, BERENGARIO, SEVERINO, JORGE, BERNARDO, NUM_PERSONAJES };
enum { POS_GUILLERMO = -1, POS_ABAD = -2, POS_LIBRO = -3, POS_PERGAMINO = -4 };   /* where a character goes */

typedef struct Personaje Personaje;
struct Personaje {
  Entidad e;                       /* first: a Personaje is an Entidad */
  int estado, contadorAnimacion;
  int bajando, enDesnivel, giradoEnDesnivel, flipX;
  int despFlipX;                   /* where the mirrored graphics are (made at start by juego.c) */
  int despX, despY;                /* offset to draw it (x4 pixels, pixels) */
  int valorPosicion;               /* what it writes on the height grid where it stands (0x10, Adso 0x20) */
  int objetos, mascaraObjetos, contadorObjetos, permisosPuertas;
  int puedeQuitarObjetos;          /* takes objects from others (the abbot, Bernardo) */
  int incrPosY;                    /* Guillermo: his sprite's step when he dies */
  const Fotograma *animacion;
  int numFotogramas;
  int esMonje, datosCara[2];       /* a monk: his face (facing right, left); the habit is the same for all */

  /* the virtual methods */
  void (*run)(Personaje *p);
  void (*ejecutaMovimiento)(Personaje *p);
  void (*avanzaAnimacionOMueve)(Personaje *p);
  void (*piensa)(Personaje *p);

  /* PersonajeConIA: the movement commands, and where it goes */
  int numBitAcciones, pensarNuevoMovimiento, accionActual, posAcciones;
  uint8_t bufAcciones[0x30];
  int mascarasPuertasBusqueda, aDondeVa, aDondeHaLlegado;
  const Entidad *posiciones;       /* the places it goes to (aDondeVa >= 0) */

  /* each character's own */
  int oldEstado, movimientosFrustados, cntParaDormir;                     /* Adso */
  int estaMuerto, estado2, contadorEnScriptorium;                         /* Malaquias (estado2 also Berengario) */
  int contador, numFrase, guillermoBienColocado, lleganLosMonjes;        /* the abbot */
  int guillermoHaCogidoElPergamino;
  int estaVivo, contadorPergamino;                                        /* Berengario, Severino */
  int estaActivo, contadorHuida;                                          /* Jorge */
  int estaEnLaAbadia;                                                     /* Bernardo */
};

extern Personaje *personajes[NUM_PERSONAJES];    /* the game's 8 (heap; juego.c) */

void pers_init(Personaje *p, Sprite *s, const Fotograma *anim, int n);
void pers_visible(Personaje *p, int posXPant, int posYPant, int prof);   /* the camera sees it: position and frame */
void pers_actualiza_sprite(Personaje *p);
void pers_marca(Personaje *p, Rejilla *r, int valor);
void pers_mueve(Personaje *p);
void pers_gira(Personaje *p, int dif);
void pers_trata_de_avanzar(Personaje *p, int dif1, int dif2, int avX, int avY);
void pers_avanza_animacion(Personaje *p);
void pers_avanza_animacion_o_mueve(Personaje *p);
void pers_incrementa(Personaje *p, int avX, int avY);
int  pers_cambio_centro(Personaje *p);

/* Guillermo: the player's controls (plat.h) turn and walk him */
extern const Fotograma ANIM_GUILLERMO[8];
void guillermo_init(Personaje *p, Sprite *s);

/* the characters that think (PersonajeConIA) */
extern const Fotograma ANIM_ADSO[8], ANIM_MONJE[8];
void ia_init(Personaje *p, Sprite *s, const Fotograma *anim);
void ia_run(Personaje *p);                       /* think, the doors it may use, move, the next commands */
void ia_ejecuta_movimiento(Personaje *p);
void ia_modifica_orientacion(Personaje *p, int oriDeseada);
void ia_avanza_posicion(Personaje *p, int dif1, int dif2, int avX, int avY);
void ia_reinicia_buffer(Personaje *p);
void ia_descartar_movimientos(Personaje *p);
void ia_escribe_comandos(Personaje *p, unsigned comandos, int bits);
int  ia_esta_cerca(Personaje *p, Personaje *otro);
int  ia_si_ha_llegado_avanza_estado(Personaje *p);

#endif
