/*
 * ABADIA47 - the characters, and what they share with the logic, the scoreboard and the phrases.
 * C translation of VIGASOCO's Abadia driver (Adso, Malaquias, Abad, Berengario, Severino, Jorge, Bernardo) by Manuel
 * Abadia - VIGASOCO's licence (LICENSE).
 */
#ifndef ABADIA_PERSONAJES_H
#define ABADIA_PERSONAJES_H
#include "ia.h"

typedef struct { PersonajeIA ia; int movimientosFrustados, oldEstado, cntParaDormir; } Adso;
typedef struct { PersonajeIA ia; int estado2, estaMuerto, contador; } Malaquias;
typedef struct { PersonajeIA ia; int guillermoHaCogidoElPergamino, contador, numFrase, lleganLosMonjes, guillermoBienColocado; } Abad;
typedef struct { PersonajeIA ia; int estado2, estaVivo, encapuchado, contador; } Berengario;
typedef struct { PersonajeIA ia; int contador, estaVivo; } Severino;
typedef struct { PersonajeIA ia; int contador, estaVivo, estaActivo, contadorHuida; } Jorge;
typedef struct { PersonajeIA ia; int estaEnLaAbadia; } Bernardo;

/* a place table in the game's memory: 3 bytes a place (x, y, orientation << 6 | height) */
void lugares_lee(const uint8_t *roms, int dir, Entidad *lugares, int n);

void adso_init(Adso *a, Sprite *s, uint8_t *roms);
void adso_frame(Adso *a);

/* the phrases and the scoreboard (marcador.c) */
void frases_muestra(int n);            /* if none is showing */
void frases_muestra_ya(int n);         /* now */
int  frases_mostrando(void);
void frases_actualiza_estado(void);
void frases_procesa(void);
void marcador_imprime(const char *s, int x, int y, int ink, int fondo);

/* the logic (logica.c) */
void logica_reinicia_lampara(void);
void logica_deja_objeto(Personaje *p);   /* the first object it carries, in front of it */
void gen_limpia_pantalla(int ink);     /* the play area to one ink */
void ia_mueve(PersonajeIA *c);

#endif
