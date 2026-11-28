/*
 * ABADIA47 - the game's logic: the days and their hours, the obsequium, the lamp, the mirror, the book, the camera,
 * the bonuses, and the actions each hour of the day brings.
 * C translation of VIGASOCO's Abadia driver (Logica, AccionesDia) by Manuel Abadia - VIGASOCO's licence (LICENSE).
 */
#ifndef ABADIA_LOGICA_H
#define ABADIA_LOGICA_H
#include "personaje.h"

enum { NOCHE, PRIMA, TERCIA, SEXTA, NONA, VISPERAS, COMPLETAS };   /* the hours of the day */

typedef struct Logica {
  int dia, momentoDia, duracionMomentoDia, oldMomentoDia, avanzarMomentoDia;
  int obsequium;                   /* 0-31 */
  int haFracasado, investigacionCompleta, bonus;
  int mascaraPuertas;              /* the doors that can be opened now */
  int espejoCerrado, numeroRomano, despDatosAlturaEspejo, despBloqueEspejo;
  int seAcabaLaNoche, haAmanecido;
  int usandoLampara, lamparaDesaparecida, tiempoUsoLampara, cambioEstadoLampara, cntTiempoAOscuras;
  int cntLeeLibroSinGuantes, pergaminoGuardado;
  int numeroAleatorio;
  int hayMovimiento, cntMovimiento;
  int numPersonajeCamara, opcionPersonajeCamara;
} Logica;

extern Logica logica;

void logica_inicia(void);                    /* a new game (iniciaPersonajes, Puertas, Objetos, the mirror) */
void logica_desp_habitacion_espejo(void);    /* once: where the mirror room's data are (and it shut) */
void logica_comprueba_lectura_libro(void);
void logica_comprueba_bonus_y_camara(void);
void logica_ejecuta_acciones_momento_dia(void);
void logica_actualiza_variables_tiempo(void);
void logica_reinicia_contadores_lampara(void);
int  logica_porcentaje_mision(void);
void logica_comprueba_abre_espejo(void);
void logica_reflejo_espejo(void);
void logica_deja_objeto(Personaje *p);
void logica_genera_numero_romano(void);
void logica_restaura_roms(void);             /* after loading a game */

/* AccionesDia */
void acciones_dia_ejecuta(void);
void acciones_coloca_objeto(int n, int x, int y, int h);
void acciones_coloca_personaje(Personaje *p, int x, int y, int h, int ori);
void acciones_efecto_espiral(void);

#endif
