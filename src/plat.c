/*
 * ABADIA47 - what the engine asks of the calculator: time, the picture, the keys (engine/plat.h).
 * (C) 2026 Victor Valdes (valdes.vj@gmail.com) - MIT (LICENSE.MIT)
 *
 * The keys, as in GB47:
 *     7 8 9        the digit block is the pad: 8 up (walk), 4 left, 6 right (turn), 5 and 2 down;
 *     4 5 6        the arrows up and down too
 *     1 2 3
 *   ENTER, R/S  button 1: leave an object (and skips the manuscript)    x  button 2    .  space
 *   7 and 9     Q and R, pressed together (the mirror)
 *   1, 3        S (yes) and N (no), when Adso asks whether you sleep
 *   <-          pause (the game's DEL)
 *   0           zoom: the room alone x1.5, the whole picture x1.2 (the scoreboard), 1:1
 *   EXIT        leave
 * The calculator reads two keys at once: a direction and a button.
 */
#include <stdlib.h>
#include <main.h>
#include <dmcp.h>
#include "cpc.h"
#include "screen.h"
#include "engine/plat.h"

static uint8_t held[IN_N], prev[IN_N];
static void sonido_paso(void);

static void one(int k, uint8_t *h) {
  switch (k) {
  case KEY_8: case KEY_UP:              h[IN_UP] = 1; break;
  case KEY_2: case KEY_5: case KEY_DOWN: h[IN_DOWN] = 1; break;
  case KEY_4:                           h[IN_LEFT] = 1; break;
  case KEY_6:                           h[IN_RIGHT] = 1; break;
  case KEY_ENTER: case KEY_RUN:         h[IN_BUTTON1] = 1; h[IN_SPACE] = 1; break;
  case KEY_MUL:                         h[IN_BUTTON2] = 1; break;
  case KEY_0:                           h[IN_ZOOM] = 1; break;
  case KEY_7:                           h[IN_Q] = 1; break;
  case KEY_9:                           h[IN_R] = 1; break;
  case KEY_1:                           h[IN_SI] = 1; break;
  case KEY_3:                           h[IN_NO] = 1; break;
  case KEY_BSP:                         h[IN_PAUSE] = 1; break;
  case KEY_DOT:                         h[IN_SPACE] = 1; break;
  case KEY_EXIT:                        h[IN_QUIT] = 1; break;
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
    if (ST(STAT_PGM_END) || ST(STAT_SUSPENDED)) { plat_sound_off(); return 1; }
    sonido_paso();
    int32_t left = (int32_t)(end - sys_current_ms());
    if (left <= 0) return 0;
    sys_delay(left > 5 ? 5 : (uint32_t)left);
    reset_auto_off();
  }
}

uint32_t plat_ms(void) { return sys_current_ms(); }

/* ------------------------------------------------------------------ the buzzer
   The effects are short phrases written for ABADIA47 (not the game's music): each note's frequency (Hz, 0 a rest)
   and length (ms). They play during the frame's wait, never stopping the game. The calculator's beep mute holds. */
typedef struct { uint16_t hz, ms; } Nota;
static const Nota S_ABRIR[]    = { { 330, 25 }, { 440, 35 }, { 0, 0 } };
static const Nota S_CERRAR[]   = { { 440, 25 }, { 247, 45 }, { 0, 0 } };
static const Nota S_COGER[]    = { { 1175, 20 }, { 1568, 30 }, { 0, 0 } };
static const Nota S_DEJAR[]    = { { 784, 20 }, { 523, 30 }, { 0, 0 } };
static const Nota S_PASOS[]    = { { 90, 4 }, { 0, 0 } };
static const Nota S_CAMPANAS[] = { { 880, 140 }, { 0, 60 }, { 659, 140 }, { 0, 60 }, { 880, 140 }, { 0, 60 },
                                   { 659, 220 }, { 0, 0 } };
static const Nota S_TINTINEO[] = { { 1319, 50 }, { 0, 40 }, { 1319, 50 }, { 0, 40 }, { 1319, 50 }, { 0, 0 } };
static const Nota S_APORREAR[] = { { 70, 40 }, { 0, 120 }, { 70, 40 }, { 0, 120 }, { 70, 40 }, { 0, 0 } };
static const Nota S_ESPEJO[]   = { { 988, 60 }, { 880, 60 }, { 784, 60 }, { 698, 60 }, { 659, 120 }, { 0, 0 } };
static const Nota *const EFECTOS[] = {
  [SND_ABRIR] = S_ABRIR, [SND_CERRAR] = S_CERRAR, [SND_COGER] = S_COGER, [SND_DEJAR] = S_DEJAR,
  [SND_PASOS] = S_PASOS, [SND_CAMPANAS] = S_CAMPANAS, [SND_TINTINEO] = S_TINTINEO, [SND_APORREAR] = S_APORREAR,
  [SND_ESPEJO] = S_ESPEJO,
};
static const Nota *sonando;
static uint32_t notaFin;

static int silencio(void) {
#ifdef ABADIA47_SIM
  return 0;
#else
  return is_beep_mute();
#endif
}

static void nota(const Nota *n) {
  if (n->hz) start_buzzer_freq((uint32_t)n->hz * 1000u); else stop_buzzer();
  notaFin = sys_current_ms() + n->ms;
}

static void sonido_paso(void) {
  if (!sonando || (int32_t)(sys_current_ms() - notaFin) < 0) return;
  sonando++;
  if (!sonando->ms) { stop_buzzer(); sonando = 0; return; }
  nota(sonando);
}

void plat_sound(int effect) {
  if (effect < 0 || effect >= (int)(sizeof EFECTOS / sizeof EFECTOS[0]) || !EFECTOS[effect] || silencio()) return;
  if (effect == SND_PASOS && sonando) return;          /* a step never cuts another sound */
  sonando = EFECTOS[effect];
  nota(sonando);
}

void plat_sound_off(void) { stop_buzzer(); sonando = 0; }
void plat_music(int tune) { (void)tune; }

/* ------------------------------------------------------------------ the pause and the saved game */
#define SAVE_DIR  "/ABADIA47"
#define SAVE_FILE "/ABADIA47/ABADIA.SAV"

int plat_pausa(const char *estado) {
  static const char *keys[] = { "SAVE", "LOAD", "", "", "", "QUIT" };
  int r = -1;
  while (key_pop() >= 0) {}
  wait_for_key_release(-1);
  for (;;) {
    lcd_fill_rect(0, LCD_Y - 2 * 21 - 2, LCD_X, 22, 0);
    lcd_setXY(t20, 4, LCD_Y - 2 * 21 - 2);
    lcd_writeText(t20, estado && *estado ? estado : "Pause.  <- or ENTER: play on");
    lcd_draw_menu_keys(keys);
    lcd_refresh();
    if (key_empty()) { sys_timer_start(0, 500); CLR_ST(STAT_RUNNING); sys_sleep(); }
    if (ST(STAT_PGM_END) || ST(STAT_SUSPENDED)) { r = PAUSA_SALIR; break; }
    int k = key_pop();
    if (k == KEY_BSP || k == KEY_ENTER) { r = PAUSA_SEGUIR; break; }
    if (k == KEY_F1) { r = PAUSA_GUARDAR; break; }
    if (k == KEY_F2) { r = PAUSA_CARGAR; break; }
    if (k == KEY_F6 || k == KEY_EXIT) { r = PAUSA_SALIR; break; }
  }
  wait_for_key_release(-1);
  while (key_pop() >= 0) {}
  lcd_fill_rect(0, LCD_Y - 2 * 21 - 2, LCD_X, 2 * 21 + 2, 0);   /* the menu's lines; the game repaints the rest */
  screen_invalidate();
  return r;
}

int plat_save(const void *buf, int len) {
  FIL *f = malloc(sizeof(FIL));
  if (!f) return -1;
  sys_disk_write_enable(1);
  check_create_dir(SAVE_DIR);
  UINT bw = 0;
  int r = -1;
  if (f_open(f, SAVE_FILE, FA_WRITE | FA_CREATE_ALWAYS) == FR_OK) {
    if (f_write(f, buf, (UINT)len, &bw) == FR_OK && bw == (UINT)len) r = 0;
    f_close(f);
  }
  sys_disk_write_enable(0);
  free(f);
  return r;
}

int plat_load(void *buf, int max) {
  FIL *f = malloc(sizeof(FIL));
  if (!f) return -1;
  UINT br = 0;
  int r = -1;
  if (f_open(f, SAVE_FILE, FA_READ) == FR_OK) {
    if (f_read(f, buf, (UINT)max, &br) == FR_OK) r = (int)br;
    f_close(f);
  }
  free(f);
  return r;
}

void plat_zoom(void) {
  screen_scale((screen_get_scale() + 1) % SCALE_CNT);
  lcd_clear_buf();
  lcd_refresh();
}
