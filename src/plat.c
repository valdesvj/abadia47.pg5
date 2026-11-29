/*
 * ABADIA47 - what the engine asks of the calculator: time, the picture, the keys (engine/plat.h).
 * (C) 2026 Victor Valdes (valdes.vj@gmail.com) - MIT (LICENSE.MIT)
 *
 * The keys, as in GB47:
 *     7 8 9        the digit block is the pad: 8 up (walk), 4 left, 6 right (turn), 5 and 2 down;
 *     4 5 6        the arrows up and down too
 *     1 2 3
 *   ENTER, R/S  button 1 (and skips the manuscript)    x  button 2    .  space
 *   + -         yes / no (Adso: "sleep? S:N")
 *   0           zoom: the room alone x1.5, the whole picture x1.2 (the scoreboard), 1:1
 *   EXIT        leave
 * The calculator reads two keys at once: a direction and a button.
 */
#include <main.h>
#include <dmcp.h>
#include "cpc.h"
#include "screen.h"
#include "engine/plat.h"
#include "engine/musica.h"
#include "sound.h"
#include "menu.h"

static uint8_t held[IN_N], prev[IN_N];

static void one(int k, uint8_t *h) {
  switch (k) {
  case KEY_8: case KEY_UP:              h[IN_UP] = 1; break;
  case KEY_2: case KEY_5: case KEY_DOWN: h[IN_DOWN] = 1; break;
  case KEY_4:                           h[IN_LEFT] = 1; break;
  case KEY_6:                           h[IN_RIGHT] = 1; break;
  case KEY_ENTER: case KEY_RUN:         h[IN_BUTTON1] = 1; h[IN_SPACE] = 1; break;
  case KEY_MUL:                         h[IN_BUTTON2] = 1; break;
  case KEY_0:                           h[IN_ZOOM] = 1; break;
  case KEY_DOT:                         h[IN_SPACE] = 1; break;
  case KEY_EXIT:                        h[IN_QUIT] = 1; break;
  case KEY_ADD:                         h[IN_YES] = 1; break;
  case KEY_SUB:                         h[IN_NO] = 1; break;
  case KEY_DIV:                         h[IN_QR] = 1; break;
  case KEY_F1:                          h[IN_MENU] = 1; break;
  default: break;
  }
}

void plat_input_update(void) {
  int k1 = 0, k2 = 0;
  for (int i = 0; i < IN_N; i++) { prev[i] = held[i]; held[i] = 0; }
  __sysfn_read_key(&k1, &k2);
  if (k1 > 0) one(k1, held);
  if (k2 > 0) one(k2, held);
  while (key_pop() >= 0) {}                   /* the keys go by read_key; DMCP's queue is emptied */
}

int plat_held(int in) { return held[in]; }
int plat_pressed(int in) { return held[in] && !prev[in]; }

int plat_sleep(int ms) {
  screen_render();
  uint32_t end = sys_current_ms() + (uint32_t)ms;
  for (;;) {                                  /* the keys are read by plat_input_update only (once a frame) */
    if (ST(STAT_PGM_END) || ST(STAT_SUSPENDED)) return 1;
    uint32_t now = sys_current_ms();
    sound_update(now);                         /* the music's 300 Hz ticks, the buzzer */
    int32_t left = (int32_t)(end - now);
    if (left <= 0) return 0;
    sys_delay(left > 4 ? 4 : (uint32_t)left);
    reset_auto_off();
  }
}

void plat_sound(int effect) { musica_sfx(effect); }

void plat_music(int tune) {
  if (tune < 0) { musica_stop(); sound_silence(); }
  else musica_tune(tune);
}

void plat_zoom(void) {
  screen_scale((screen_get_scale() + 1) % SCALE_CNT);
  lcd_clear_buf();
  lcd_refresh();
}

uint32_t plat_ms(void) { return sys_current_ms(); }

int plat_menu(void) { return menu_juego(); }       /* MENU_* and PLAT_* are the same numbers */
int plat_frame_ms(void) { return menu_frame_ms(); }
