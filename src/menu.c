/*
 * ABADIA47 - the game's menu (F1 or SETUP in the game): continue, save, load, sound, screen, speed, quit;
 * and the settings file. (C) 2026 Victor Valdes (valdes.vj@gmail.com) - MIT (LICENSE.MIT)
 *
 * Saves: /ABADIA47/SLOT1.SAV ... SLOT4.SAV. Settings: /ABADIA47/ABADIA47.CFG (sound, screen, speed).
 * A save keeps the engine's state and the few bytes of the game's memory the game changes; it is only good for
 * the same build of ABADIA47 and the same game files.
 */
#include <main.h>
#include <dmcp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "screen.h"
#include "sound.h"
#include "menu.h"
#include "engine/plat.h"
#include "engine/logica.h"
#include "engine/partida.h"

#define DIR   "/ABADIA47"
#define SLOTS 4

int menu_velocidad = VEL_NORMAL;
static const char *const velocidades[VEL_N] = { "NORMAL (as the CPC)", "FAST", "AS FAST AS IT GOES" };
static const int frame_ms[VEL_N] = { 120, 80, 0 };
static const char *const escalas[SCALE_CNT] = { "THE ROOM x1.5", "ALL x1.2 (scoreboard)", "ALL 1:1" };

int menu_frame_ms(void) { return frame_ms[menu_velocidad]; }

static void text(int x, int y, const char *s, int inv) {
  uint8_t lnf = t20->lnfill, nl = t20->newln;
  t20->lnfill = 0; t20->newln = 0; t20->inv = (uint8_t)inv;
  lcd_setXY(t20, x, y);
  lcd_writeText(t20, s);
  t20->inv = 0; t20->lnfill = lnf; t20->newln = nl;
}

static void bar(const char *s) { lcd_fill_rect(0, 0, LCD_X, 22, 1); text(4, 1, s, 1); }

/* ------------------------------------------------------------------ the settings */
typedef struct { uint32_t magia; int32_t sonido, escala, velocidad; } Config;
#define CFG_MAGIA 0x47464331u
#define CFG DIR "/ABADIA47.CFG"

void menu_lee_config(void) {
  FIL *f = malloc(sizeof(FIL));
  Config c; UINT n = 0;
  if (!f) return;
  if (f_open(f, CFG, FA_READ) == FR_OK) {
    if (f_read(f, &c, sizeof c, &n) == FR_OK && n == sizeof c && c.magia == CFG_MAGIA) {
      if (c.sonido >= 0 && c.sonido < SOUND_MODES) sound_mode(c.sonido);
      if (c.escala >= 0 && c.escala < SCALE_CNT) screen_scale(c.escala);
      if (c.velocidad >= 0 && c.velocidad < VEL_N) menu_velocidad = c.velocidad;
    }
    f_close(f);
  }
  free(f);
}

static void guarda_config(void) {
  FIL *f = malloc(sizeof(FIL));
  Config c = { CFG_MAGIA, sound_get_mode(), screen_get_scale(), menu_velocidad };
  UINT n;
  if (!f) return;
  sys_disk_write_enable(1);
  check_create_dir(DIR);
  if (f_open(f, CFG, FA_WRITE | FA_CREATE_ALWAYS) == FR_OK) { f_write(f, &c, sizeof c, &n); f_close(f); }
  sys_disk_write_enable(0);
  free(f);
}

/* ------------------------------------------------------------------ the saves */
static void nombre(int slot, char *p) { sprintf(p, DIR "/SLOT%d.SAV", slot); }

/* what a slot holds: "day 3, hour 5", "empty" or "other version" */
static void describe(int slot, char *out) {
  char p[40];
  FIL *f = malloc(sizeof(FIL));
  uint8_t cab[64]; UINT n = 0;
  int d, m;
  strcpy(out, "empty");
  if (!f) return;
  nombre(slot, p);
  if (f_open(f, p, FA_READ) == FR_OK) {
    f_read(f, cab, sizeof cab, &n);
    if (partida_info(cab, (int)n, &d, &m)) sprintf(out, "day %d, hour %d of 7", d, m + 1);
    else strcpy(out, "another version: can't be loaded");
    f_close(f);
  }
  free(f);
}

static int guarda(int slot) {
  int tam = partida_tam(), r = -1;
  uint8_t *b = malloc((size_t)tam);
  FIL *f = malloc(sizeof(FIL));
  char p[40]; UINT n;
  if (b && f) {
    tam = partida_guarda(b);
    nombre(slot, p);
    sys_disk_write_enable(1);
    check_create_dir(DIR);
    if (f_open(f, p, FA_WRITE | FA_CREATE_ALWAYS) == FR_OK) {
      if (f_write(f, b, (UINT)tam, &n) == FR_OK && n == (UINT)tam) r = 0;
      f_close(f);
    }
    sys_disk_write_enable(0);
  }
  free(b); free(f);
  return r;
}

static int carga(int slot) {
  FIL *f = malloc(sizeof(FIL));
  char p[40]; UINT n;
  int r = -1;
  if (!f) return -1;
  nombre(slot, p);
  if (f_open(f, p, FA_READ) == FR_OK) {
    int tam = (int)f_size(f);
    uint8_t *b = malloc((size_t)tam);
    if (b && f_read(f, b, (UINT)tam, &n) == FR_OK && n == (UINT)tam) r = partida_carga(b, tam);
    free(b);
    f_close(f);
  }
  free(f);
  return r;
}

/* ------------------------------------------------------------------ the menu */
static int tecla(void) {                         /* the next key pressed (key_pop); -1 if the program must end */
  for (;;) {
    if (ST(STAT_PGM_END) || ST(STAT_SUSPENDED)) return -1;
    if (key_empty()) { sys_timer_start(0, 500); CLR_ST(STAT_RUNNING); sys_sleep(); continue; }
    int k = key_pop();
    if (k > 0) return k;
  }
}

static int elige_slot(const char *titulo, char *msg) {
  char d[48], l[64];
  lcd_refresh_wait();
  lcd_clear_buf();
  bar(titulo);
  for (int s = 1; s <= SLOTS; s++) {
    describe(s, d);
    sprintf(l, "%d  %s", s, d);
    text(4, 30 + 26 * (s - 1), l, 0);
  }
  text(4, 150, "1-4: the slot.  EXIT: back", 0);
  if (msg && *msg) text(4, 180, msg, 0);
  lcd_refresh();
  for (;;) {
    int k = tecla();
    if (k < 0 || k == KEY_EXIT || k == KEY_BSP) return 0;
    if (k == KEY_1) return 1;                    /* the digit keys' codes are not in order */
    if (k == KEY_2) return 2;
    if (k == KEY_3) return 3;
    if (k == KEY_4) return 4;
  }
}

static void dibuja(const char *msg) {
  char l[64];
  lcd_refresh_wait();
  lcd_clear_buf();
  bar("ABADIA47 " PROGRAM_VERSION "   menu");
  sprintf(l, "Day %d, hour %d of 7", logica.dia, logica.momentoDia + 1);
  text(4, 26, l, 0);
  text(4, 52, "1  Continue", 0);
  text(4, 74, "2  Save the game", 0);
  text(4, 96, "3  Load a game", 0);
  sprintf(l, "4  Sound: %s", sound_mode_name(sound_get_mode())); text(4, 118, l, 0);
  sprintf(l, "5  Screen: %s", escalas[screen_get_scale()]); text(4, 140, l, 0);
  sprintf(l, "6  Speed: %s", velocidades[menu_velocidad]); text(4, 162, l, 0);
  text(4, 184, "7  Quit the game", 0);
  if (msg && *msg) text(4, 210, msg, 0);
  lcd_refresh();
}

int menu_juego(void) {
  char msg[64] = "";
  int cambios = 0, r = MENU_SEGUIR;
  plat_music(-1);
  wait_for_key_release(-1);
  while (!key_empty()) key_pop();
  for (;;) {
    dibuja(msg);
    msg[0] = 0;
    int k = tecla();
    if (k < 0) { r = MENU_SALIR; break; }
    if (k == KEY_1 || k == KEY_EXIT || k == KEY_ENTER || k == KEY_F1) break;
    if (k == KEY_2) {
      int s = elige_slot("Save the game in", NULL);
      if (s) strcpy(msg, guarda(s) ? "Not saved: the disk?" : "Saved.");
    }
    if (k == KEY_3) {
      int s = elige_slot("Load the game from", NULL);
      if (s) {
        if (carga(s) == 0) { r = MENU_CARGADO; break; }
        strcpy(msg, "That slot can't be loaded.");
      }
    }
    if (k == KEY_4) { sound_mode((sound_get_mode() + 1) % SOUND_MODES); cambios = 1; }
    if (k == KEY_5) { screen_scale((screen_get_scale() + 1) % SCALE_CNT); cambios = 1; }
    if (k == KEY_6) { menu_velocidad = (menu_velocidad + 1) % VEL_N; cambios = 1; }
    if (k == KEY_7) { r = MENU_SALIR; break; }
  }
  if (cambios) guarda_config();
  wait_for_key_release(-1);
  while (!key_empty()) key_pop();
  lcd_clear_buf();
  lcd_refresh();
  screen_invalidate();
  return r;
}
