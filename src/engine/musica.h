/*
 * ABADIA47 - the game's music and sound effects player.
 * C translation of the Amstrad code (0x0f96-0x1378 in Manuel Abadia's disassembly) - VIGASOCO's licence (LICENSE).
 *
 * It reads the game's own note data from the player's files and keeps what the Amstrad's sound chip (AY-3-8912)
 * would have: each channel's tone period, volume, and whether its tone or noise is on. src/sound.c plays that on
 * the DM42n's buzzer. musica_tick() runs at the Amstrad's interrupt rate, 300 times a second.
 */
#ifndef ABADIA_MUSICA_H
#define ABADIA_MUSICA_H
#include <stdint.h>

#define MUSICA_HZ 300

/* the tunes */
enum { TUNE_INTRO, TUNE_FINAL };
/* the sound effects: the entry points 0x0ffd-0x102f, named by where the game calls them */
enum { SFX_ESPEJO,      /* 0x0ffd  the mirror opens (0x3361) */
       SFX_PASOS,       /* 0x1002  Guillermo walks (0x2620) */
       SFX_BUCLE,       /* 0x1007  the main loop (0x41ab), only on a free channel */
       SFX_TINTINEO,    /* 0x100c  the left wing's doors open (0x5f48) */
       SFX_CAMPANAS,    /* 0x1011  the bells (0x5f8f) */
       SFX_CERRAR,      /* 0x1016  a door closes (0x0daa) */
       SFX_ABRIR,       /* 0x101b  a door opens (0x0da6) */
       SFX_HABLA,       /* 0x1020  a phrase is said (0x3b73) */
       SFX_COGER,       /* 0x1025  an object picked up (0x5090) */
       SFX_AVISO,       /* 0x102a  a warning (0x635a) */
       SFX_DEJAR,       /* 0x102f  an object left (0x508c) */
       SFX_N };

typedef struct {
  int activo;                       /* the channel makes sound now */
  int periodo;                      /* the AY tone period: frequency = 62500 / periodo Hz */
  int volumen;                      /* 0-15 (15 when the hardware envelope drives it) */
  int tono, ruido;                  /* its tone and noise are on */
} CanalAY;

void musica_init(uint8_t *roms);
void musica_tune(int tune);         /* starts a tune (the final one is put in place first, as the game does) */
void musica_sfx(int sfx);
void musica_stop(void);
void musica_tick(void);             /* one Amstrad interrupt */
int  musica_playing(void);
const CanalAY *musica_canales(void);   /* 3 channels */
int  musica_ruido(void);            /* the noise period (0-31) */

#endif
