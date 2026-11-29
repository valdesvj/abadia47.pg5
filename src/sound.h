/*
 * ABADIA47 - the game's three sound channels on the DM42n's one buzzer. (C) 2026 Victor Valdes - MIT (LICENSE.MIT)
 */
#ifndef SOUND_H
#define SOUND_H
#include <stdint.h>

enum { SOUND_ARPEGGIO, SOUND_MELODY, SOUND_OFF, SOUND_MODES };

void sound_mode(int mode);
int  sound_get_mode(void);
void sound_update(uint32_t now_ms);     /* runs the player's 300 Hz ticks owed, and sets the buzzer */
void sound_silence(void);
const char *sound_mode_name(int mode);

#endif
