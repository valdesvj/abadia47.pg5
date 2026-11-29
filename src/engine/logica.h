/*
 * ABADIA47 - the game's logic: the day and its hours, the obsequium, objects, doors, the characters' states.
 * C translation of VIGASOCO's Abadia driver (Logica, AccionesDia) by Manuel Abadia - VIGASOCO's licence (LICENSE).
 */
#ifndef ABADIA_LOGICA_H
#define ABADIA_LOGICA_H
#include "personaje.h"

#define NUM_PERSONAJES 8

/* the objects' bits (as the game: bit 7 the first object) */
enum { LIBRO = 0x80, GUANTES = 0x40, GAFAS = 0x20, PERGAMINO = 0x10, LLAVE1 = 0x08, LLAVE2 = 0x04, LLAVE3 = 0x02,
       LAMPARA = 0x01 };

/* the hours of the day */
enum { NOCHE, PRIMA, TERCIA, SEXTA, NONA, VISPERAS, COMPLETAS };

typedef struct Logica {
  Personaje *personajes[NUM_PERSONAJES];   /* Guillermo, Adso, Malaquias, the Abbot, Berengario, Severino, Jorge,
                                              Bernardo */
  int numPersonajes;
  int hayMovimiento;
  int mascaraPuertas;
  int dia, momentoDia, duracionMomentoDia, oldMomentoDia, avanzarMomentoDia;
  int obsequium, haFracasado, investigacionCompleta, bonus;
  int seAcabaLaNoche, haAmanecido, usandoLampara, lamparaDesaparecida, tiempoUsoLampara, cambioEstadoLampara,
      cntTiempoAOscuras;
  int cntLeeLibroSinGuantes, pergaminoGuardado, numeroRomano, despDatosAlturaEspejo, despBloqueEspejo;
  int seAbreElEspejo, espejoCerrado, numPersonajeCamara, opcionPersonajeCamara;
  int libroDesaparecido;
  int guillermoMuerto;
  int estadoGuillermo;            /* Guillermo's state (the falls, the death) */
  int contadorRespuesta, frasesPendientes;
  int cntMovimiento;              /* frames without moving */
  int numPersonajeIluminado;
  int numeroAleatorio;             /* Adso's first command byte, used as a random number (0x3c9d) */
} Logica;

extern Logica logica;

void logica_numero_romano(void);

#endif
