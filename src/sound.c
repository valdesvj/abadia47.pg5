/*
 * ABADIA47 - the game's three sound channels on the DM42n's one buzzer. (C) 2026 Victor Valdes - MIT (LICENSE.MIT)
 *
 * engine/musica.c says what the Amstrad's sound chip plays on its three channels; the buzzer plays one square wave
 * at a time, so the C64 tricks (as in C64FX):
 *   ARPEGGIO  the sounding channels in turn, 16 ms each, the lowest-numbered (the tune's lead) twice as often: the
 *             ear hears the harmony, the melody in front
 *   MELODY    only the first sounding channel
 *   OFF       silence
 * The buzzer has no volume: a channel sounds while its volume is above 3, so the game's own volume envelopes cut
 * the notes short (a plucked sound) instead of fading them. Noise (drums, steps) is a random pitch each slot. The
 * pitch is set in thousandths of a hertz, so the game's slides and vibrato come through.
 */
#include <main.h>
#include <dmcp.h>
#include "engine/musica.h"
#include "sound.h"

#define SLOT_MS 16
#define MIN_VOL 4

static int mode = SOUND_ARPEGGIO;
static uint32_t last_ms, last_slot;
static int acc;                        /* thousandths of a 300 Hz tick owed */
static int slot;
static uint32_t on_mhz;                /* the buzzer's frequency now (0 off) */
static uint32_t rnd = 0x1234567;

const char *sound_mode_name(int m) {
  static const char *n[SOUND_MODES] = { "ARPEG", "MELODY", "OFF" };
  return n[m % SOUND_MODES];
}

void sound_mode(int m) { mode = m % SOUND_MODES; sound_silence(); }
int  sound_get_mode(void) { return mode; }

static void buzzer(uint32_t mhz) {
  if (mhz == on_mhz) return;
  on_mhz = mhz;
  if (mhz) start_buzzer_freq(mhz); else stop_buzzer();
}

void sound_silence(void) { on_mhz = 1; buzzer(0); }

static uint32_t chan_mhz(const CanalAY *c) {
  if (c->ruido) {                                  /* noise: a random pitch, 1-4 kHz */
    rnd = rnd * 1103515245u + 12345u;
    return 1000000u + (rnd >> 8) % 3000000u;
  }
  if (c->periodo < 8) return 0;                    /* above 7.8 kHz: not a note */
  uint32_t mhz = 62500000u / (uint32_t)c->periodo; /* 1 MHz / (16 x period), in mHz */
  while (mhz < 200000u) mhz *= 2;                  /* the buzzer is weak below 200 Hz: up an octave */
  return mhz;
}

void sound_update(uint32_t now) {
  uint32_t dt = now - last_ms;
  last_ms = now;
  if (dt > 100) dt = 100;                          /* after a long draw: don't rush the tune */
  acc += (int)dt * MUSICA_HZ;
  while (acc >= 1000) { acc -= 1000; musica_tick(); }
  if (mode == SOUND_OFF || !musica_playing()) { buzzer(0); return; }
  if (now - last_slot < SLOT_MS) return;
  last_slot = now;
  const CanalAY *c = musica_canales();
  int on[3], n = 0;
  for (int i = 0; i < 3; i++)
    if (c[i].activo && c[i].volumen >= MIN_VOL) on[n++] = i;
  if (!n) { buzzer(0); return; }
  int pick;
  if (mode == SOUND_MELODY || n == 1) pick = on[0];
  else {                                           /* the lead twice: 0 0 1 (2 channels), 0 1 0 2 (3) */
    static const int seq2[3] = { 0, 0, 1 }, seq3[4] = { 0, 1, 0, 2 };
    pick = (n == 2) ? on[seq2[slot % 3]] : on[seq3[slot % 4]];
    slot++;
  }
  buzzer(chan_mhz(&c[pick]));
}
