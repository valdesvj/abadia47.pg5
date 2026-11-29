/*
 * ABADIA47 - saving and loading a game. MIT licence (LICENSE.MIT), (c) 2026 Victor Valdes.
 */
#ifndef ABADIA_PARTIDA_H
#define ABADIA_PARTIDA_H
#include <stdint.h>

int partida_tam(void);                                   /* the bytes a save takes */
int partida_guarda(uint8_t *out);                        /* the game into out; returns the bytes */
int partida_carga(const uint8_t *in, int tam);           /* 0 ok, -1 not a save of this build */
int partida_info(const uint8_t *in, int tam, int *dia, int *momento);   /* 1 if a save of this build */
#endif
