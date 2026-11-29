/*
 * ABADIA47 - saving and loading a game. MIT licence (LICENSE.MIT), (c) 2026 Victor Valdes.
 *
 * A saved game is the engine's state as it is in memory: the characters and sprites, the logic, the doors, the
 * objects, the graphics engine, the path finder, the monks' places, and the few bytes of the game's memory that
 * the game changes (the room connections the doors open, the mirror). Nothing of the game itself is in it beyond
 * those bytes, which come from the player's own disk.
 *
 * The state holds pointers (into the characters' block, the game's memory, the monks' places). The save keeps
 * where each of those blocks was; on loading, a word that pointed into one is moved to where the block is now.
 * A save from another build (other struct sizes) is refused.
 */
#include <stdint.h>
#include <string.h>
#include "partida.h"
#include "motor.h"
#include "ia.h"
#include "logica.h"
#include "entidades.h"
#include "buscador.h"
#include "personajes.h"
#include "marcador.h"
#include "juego.h"

void *juego_estado(int *tam);
Entidad *monjes_lugares(int *n);
void logica_escribe_numero_romano(void);
void juego_tras_cargar(void);

#define MAGIA 0x37344241u                 /* "AB47" */

typedef struct { uintptr_t base; uint32_t tam; } Bloque;
typedef struct { void *p; uint32_t tam; } Zona;

/* the blocks pointers may point into: the characters' block, the game's memory, the monks' places, and the
   engine's own tables (fixed on the calculator, not on a PC) */
#define NBLOQUES 8
static int bloques(Bloque *b) {
  int t, n;
  b[0].base = (uintptr_t)juego_estado(&t); b[0].tam = (uint32_t)t;
  b[1].base = (uintptr_t)(abadia_roms - 0x4000); b[1].tam = 0x24000;
  b[2].base = (uintptr_t)monjes_lugares(&n); b[2].tam = (uint32_t)(n * (int)sizeof(Entidad));
  b[3].base = (uintptr_t)&logica; b[3].tam = sizeof logica;
  b[4].base = (uintptr_t)puertas; b[4].tam = sizeof puertas;
  b[5].base = (uintptr_t)objetos; b[5].tam = sizeof objetos;
  b[6].base = (uintptr_t)&motor; b[6].tam = sizeof motor;
  b[7].base = (uintptr_t)&buscador; b[7].tam = sizeof buscador;
  return NBLOQUES;
}

/* what is saved, in order */
static int zonas(Zona *z) {
  int t, n = 0, k;
  z[n].p = juego_estado(&t); z[n++].tam = (uint32_t)t;
  z[n].p = &logica; z[n++].tam = sizeof logica;
  z[n].p = puertas; z[n++].tam = sizeof puertas;
  z[n].p = objetos; z[n++].tam = sizeof objetos;
  z[n].p = &motor; z[n++].tam = sizeof motor;
  z[n].p = &buscador; z[n++].tam = sizeof buscador;
  z[n].p = monjes_lugares(&k); z[n++].tam = (uint32_t)(k * (int)sizeof(Entidad));
  return n;
}

/* the game's memory the game changes: the room connections (the doors), the mirror's heights and block */
typedef struct { uint32_t dir, tam; } Parche;
static int parches(Parche *p) {
  int n = 0;
  p[n].dir = 0x05cd; p[n++].tam = 0x0700 - 0x05cd;
  if (logica.despDatosAlturaEspejo) { p[n].dir = (uint32_t)logica.despDatosAlturaEspejo; p[n++].tam = 5; }
  if (logica.despBloqueEspejo) { p[n].dir = (uint32_t)logica.despBloqueEspejo - 2; p[n++].tam = 3; }
  return n;
}

static uint32_t version(void) {                  /* the struct sizes: a save from another build is refused */
  Zona z[8];
  uint32_t v = 2166136261u;
  int n = zonas(z);
  for (int i = 0; i < n; i++) v = (v ^ z[i].tam) * 16777619u;
  v = (v ^ NBLOQUES) * 16777619u;
  return (v ^ (uint32_t)sizeof(void *)) * 16777619u;
}

typedef struct { uint32_t magia, version, dia, momento; } Cabecera;

int partida_tam(void) {
  Zona z[8]; Parche p[4]; Bloque b[NBLOQUES];
  int n = zonas(z), np, nb = bloques(b), t = (int)sizeof(Cabecera) + nb * (int)sizeof(Bloque);
  for (int i = 0; i < n; i++) t += (int)z[i].tam;
  np = parches(p);
  for (int i = 0; i < np; i++) t += (int)(sizeof(Parche) + p[i].tam);
  return t + (int)sizeof(uint32_t);
}

int partida_guarda(uint8_t *out) {
  Zona z[8]; Parche p[4]; Bloque b[NBLOQUES];
  uint8_t *o = out;
  Cabecera c = { MAGIA, version(), (uint32_t)logica.dia, (uint32_t)logica.momentoDia };
  memcpy(o, &c, sizeof c); o += sizeof c;
  int nb = bloques(b);
  memcpy(o, b, (size_t)nb * sizeof(Bloque)); o += (size_t)nb * sizeof(Bloque);
  int n = zonas(z);
  for (int i = 0; i < n; i++) { memcpy(o, z[i].p, z[i].tam); o += z[i].tam; }
  int np = parches(p);
  uint32_t k = (uint32_t)np;
  memcpy(o, &k, sizeof k); o += sizeof k;
  for (int i = 0; i < np; i++) {
    memcpy(o, &p[i], sizeof p[i]); o += sizeof p[i];
    memcpy(o, abadia_roms + p[i].dir, p[i].tam); o += p[i].tam;
  }
  return (int)(o - out);
}

int partida_info(const uint8_t *in, int tam, int *dia, int *momento) {
  Cabecera c;
  if (tam < (int)sizeof c) return 0;
  memcpy(&c, in, sizeof c);
  if (c.magia != MAGIA || c.version != version()) return 0;
  *dia = (int)c.dia; *momento = (int)c.momento;
  return 1;
}

/* a pointer-sized word that pointed into an old block is moved into the block where it is now */
static void reubica(uint8_t *p, uint32_t tam, const Bloque *viejo, const Bloque *nuevo, int nb) {
  for (uint32_t i = 0; i + sizeof(uintptr_t) <= tam; i += sizeof(uintptr_t)) {
    uintptr_t v;
    memcpy(&v, p + i, sizeof v);
    if (!v) continue;
    for (int k = 0; k < nb; k++)
      if (v >= viejo[k].base && v < viejo[k].base + viejo[k].tam) {
        v = v - viejo[k].base + nuevo[k].base;
        memcpy(p + i, &v, sizeof v);
        break;
      }
  }
}

int partida_carga(const uint8_t *in, int tam) {
  Zona z[8]; Bloque viejo[NBLOQUES], nuevo[NBLOQUES];
  int d, m;
  if (!partida_info(in, tam, &d, &m)) return -1;
  const uint8_t *i = in + sizeof(Cabecera), *fin = in + tam;
  int nb = bloques(nuevo);
  memcpy(viejo, i, (size_t)nb * sizeof(Bloque)); i += (size_t)nb * sizeof(Bloque);
  for (int k = 0; k < nb; k++) if (viejo[k].tam != nuevo[k].tam) return -1;
  /* what points into the program itself (each monk's thinking, the animation tables) stays as this run has it */
  void (*piensa[NUM_PERSONAJES])(PersonajeIA *);
  const Fotograma *anim[NUM_PERSONAJES];
  for (int k = 0; k < NUM_PERSONAJES; k++) {
    anim[k] = logica.personajes[k]->animacion;
    piensa[k] = k ? ((PersonajeIA *)logica.personajes[k])->piensa : 0;
  }
  Personaje *pers[NUM_PERSONAJES];
  memcpy(pers, logica.personajes, sizeof pers);
  int n = zonas(z);
  for (int k = 0; k < n; k++) {
    if (i + z[k].tam > fin) return -1;
    memcpy(z[k].p, i, z[k].tam); i += z[k].tam;
    reubica(z[k].p, z[k].tam, viejo, nuevo, nb);
  }
  for (int k = 0; k < NUM_PERSONAJES; k++) {
    int propia = (uintptr_t)anim[k] >= nuevo[0].base && (uintptr_t)anim[k] < nuevo[0].base + nuevo[0].tam;
    if (!propia) pers[k]->animacion = anim[k];       /* a table of the program (a monk's own is in the block) */
    if (k) ((PersonajeIA *)pers[k])->piensa = piensa[k];
  }
  uint32_t np;
  memcpy(&np, i, sizeof np); i += sizeof np;
  for (uint32_t k = 0; k < np && k < 4; k++) {
    Parche p;
    memcpy(&p, i, sizeof p); i += sizeof p;
    if (p.dir + p.tam > 0x20000 || i + p.tam > fin) return -1;
    memcpy(abadia_roms + p.dir, i, p.tam); i += p.tam;
  }
  logica_escribe_numero_romano();
  juego_tras_cargar();
  return 0;
}
