/*
 * ABADIA47 for the SwissMicros DM42n (DMCP5 native program, .pg5): La Abadía del Crimen, a native port.
 * (C) 2026 Victor Valdes (valdes.vj@gmail.com) - MIT (LICENSE.MIT) for this file
 *
 * Step 1, the disk check: reads the player's own ABADIA.DSK (or one picked with F1), checks its size and CRC-32, or
 * else the game's AMSDOS files ABADIA0.BIN ... ABADIA8.BIN (the unprotected release), from the folder /ABADIA47 or
 * the disk's root, puts the game's memory together from its tracks (dsk.c, 0x24000 bytes in the heap) and shows the monks'
 * phrases decoded from the game's own tables (frases.c), UP/DOWN to step through them. When the engine is in (the C
 * translation of VIGASOCO's Abadia driver), this file becomes its loop: one game frame, the screen in four greys,
 * the buzzer.
 */
#include <main.h>
#include <dmcp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dsk.h"
#include "frases.h"
#include "cpc.h"
#include "screen.h"
#include "engine/pergamino.h"
#include "engine/generador.h"
#include "engine/juego.h"
#include "engine/musica.h"
#include "sound.h"
#include "menu.h"

#define DIR      "/ABADIA47"
#define DSK_PATH DIR "/ABADIA.DSK"

static uint8_t *image;                           /* the game's memory: DSK_IMAGE_SIZE bytes */
static char path[128] = DSK_PATH;
static char status[80] = "";
static uint32_t crc;
static int frase;                                /* the phrase shown */

/* ------------------------------------------------------------------ text */
static void text(int x, int y, const char *s, int inv) {
  uint8_t lnf = t20->lnfill, nl = t20->newln;
  t20->lnfill = 0; t20->newln = 0; t20->inv = (uint8_t)inv;
  lcd_setXY(t20, x, y);
  lcd_writeText(t20, s);
  t20->inv = 0; t20->lnfill = lnf; t20->newln = nl;
}

static void bar(const char *s) { lcd_fill_rect(0, 0, LCD_X, 22, 1); text(4, 1, s, 1); }

/* the text wrapped at width characters, from line y down; returns the next y */
static int wrap(int y, const char *s, int width) {
  char line[48];
  while (*s && y < LCD_Y - 40) {
    int n = (int)strlen(s);
    if (n > width) { n = width; while (n > 0 && s[n] != ' ') n--; if (n == 0) n = width; }
    memcpy(line, s, (size_t)n); line[n] = 0;
    text(4, y, line, 0);
    y += 21;
    s += n; while (*s == ' ') s++;
  }
  return y;
}

/* ------------------------------------------------------------------ the disk */
static int rd(void *ctx, uint32_t off, void *dst, uint32_t n) {
  FIL *f = ctx; UINT br;
  if (f_lseek(f, off) != FR_OK || f_read(f, dst, n, &br) != FR_OK) return 1;
  return br != n;
}

static int load(const char *p) {
  FIL *f = malloc(sizeof(FIL));
  if (!f) { strcpy(status, "no memory"); return 0; }
  if (f_open(f, p, FA_READ) != FR_OK) { snprintf(status, sizeof status, "%.60s: not found", p); free(f); return 0; }
  uint32_t size = (uint32_t)f_size(f);
  if (size != DSK_FILE_SIZE) snprintf(status, sizeof status, "size %lu, the game's is %lu", (unsigned long)size,
                                      (unsigned long)DSK_FILE_SIZE);
  crc = dsk_crc32(rd, f, size);
  if (!image) image = malloc(DSK_IMAGE_SIZE);
  uint8_t *work = malloc(DSK_WORK_SIZE);
  int e = (!image || !work) ? DSK_EMEM : dsk_load(rd, f, image, work);
  free(work);
  f_close(f); free(f);
  if (e) { snprintf(status, sizeof status, "%s", dsk_error(e)); return 0; }
  if (size == DSK_FILE_SIZE)
    snprintf(status, sizeof status, "CRC %08lX %s", (unsigned long)crc, crc == DSK_CRC32 ? "(the game's)" : "(other copy)");
  return 1;
}

/* where the game is looked for: the ABADIA47 folder, then the disk's root */
static const char *const dirs[] = { DIR, "" };

/* the game as the AMSDOS files ABADIA0-8.BIN in dir */
static int load_bins(const char *dir) {
  FIL *f = malloc(sizeof(FIL));
  if (!image) image = malloc(DSK_IMAGE_SIZE);
  if (!f || !image) { strcpy(status, "no memory"); free(f); return 0; }
  memset(image, 0, DSK_IMAGE_SIZE);
  for (int i = 0; i < DSK_BINS; i++) {
    char p[64];
    snprintf(p, sizeof p, "%s/%s", dir, dsk_bin_name(i));
    if (f_open(f, p, FA_READ) != FR_OK) { snprintf(status, sizeof status, "%s: not found", p); free(f); return 0; }
    int e = dsk_load_bin(rd, f, i, image);
    f_close(f);
    if (e) { snprintf(status, sizeof status, "%s: %s", dsk_bin_name(i), dsk_error(e)); free(f); return 0; }
  }
  free(f);
  snprintf(path, sizeof path, "%s/ABADIA0-8.BIN", dir);
  snprintf(status, sizeof status, "the %d AMSDOS files", DSK_BINS);
  return 1;
}

/* the disk image, or else the AMSDOS files: in /ABADIA47, then in the root */
static int load_game(void) {
  for (unsigned d = 0; d < sizeof dirs / sizeof dirs[0]; d++) {
    snprintf(path, sizeof path, "%s/ABADIA.DSK", dirs[d]);
    if (load(path)) return 1;
    if (load_bins(dirs[d])) return 1;
  }
  snprintf(path, sizeof path, "%s", DSK_PATH);
  strcpy(status, "the game is not in " DIR " or in /");
  return 0;
}

/* the title picture (the first 16 KB of the game: an Amstrad mode 0 screen) in four greys, until a key */
static void title(void) {
  if (cpc_init() || screen_init()) { strcpy(status, "no memory for the picture"); return; }
  lcd_clear_buf();
  lcd_refresh();
  int was = screen_get_scale();
  if (was == SCALE_ROOM) screen_scale(SCALE_FULL);
  cpc_set_palette(PAL_INTRO, 16);
  cpc_show_mode0(image);
  screen_invalidate();
  screen_render();
  lcd_refresh_wait();
  while (!key_empty()) key_pop();
  for (;;) {
    if (key_empty()) { sys_timer_start(0, 500); CLR_ST(STAT_RUNNING); sys_sleep(); }
    if (ST(STAT_PGM_END) || ST(STAT_SUSPENDED)) break;
    if (key_pop() > 0) break;
  }
  screen_scale(was);
  wait_for_key_release(-1);
}

/* the first manuscript, as the game shows it before it starts (BUTTON1/ENTER skips, EXIT leaves) */
static void manuscript(void) {
  if (cpc_init() || screen_init()) { strcpy(status, "no memory for the picture"); return; }
  lcd_clear_buf();
  lcd_refresh();
  int was = screen_get_scale();
  if (was == SCALE_ROOM) screen_scale(SCALE_FULL);
  screen_invalidate();
  musica_init(image + 0x4000);
  musica_tune(TUNE_INTRO);                         /* 0x24d8: the first manuscript's music */
  pergamino_muestra(image + 0x4000, manuscrito_inicio(image + 0x4000));
  musica_stop();
  sound_silence();
  screen_scale(was);
  wait_for_key_release(-1);
  while (!key_empty()) key_pop();
}

/* the abbey's rooms, built by the C engine from the game's data: UP/DOWN the next room, EXIT back */
static void rooms(void) {
  if (cpc_init() || screen_init()) { strcpy(status, "no memory for the picture"); return; }
  uint8_t *roms = image + 0x4000;
  if (gen_init(roms)) { strcpy(status, "no memory for the rooms"); return; }
  lcd_clear_buf();
  lcd_refresh();
  screen_invalidate();
  cpc_set_palette(PAL_GAME[PAL_DAY], 4);
  int n = 0, total = 0;
  for (int d = 0x1c000; roms[d] && d < 0x20000 && total < 256; d += roms[d]) total++;
  for (;;) {
    for (int j = 0; j < CPC_H; j++) for (int i = 0; i < CPC_W; i++) cpc_mode1(i, j, 3);
    gen_limpia(0);
    gen_genera(roms + gen_dir_pantalla(n) + 1);
    gen_dibuja(0);
    screen_render();
    if (screen_get_scale() == SCALE_ONE) {           /* the room's number, where the picture leaves room */
      char s[40];
      sprintf(s, "Room %d of %d   0: zoom", n, total);
      lcd_fill_rect(0, 0, LCD_X, 20, 0);
      text(4, 0, s, 0);
      lcd_refresh();
    }
    int k;
    for (;;) {
      if (key_empty()) { sys_timer_start(0, 500); CLR_ST(STAT_RUNNING); sys_sleep(); }
      if (ST(STAT_PGM_END) || ST(STAT_SUSPENDED)) return;
      k = key_pop();
      if (k > 0) break;
    }
    if (k == KEY_EXIT) break;
    if (k == KEY_0) { screen_scale((screen_get_scale() + 1) % SCALE_CNT); lcd_clear_buf(); lcd_refresh(); }
    if (k == KEY_DOWN || k == KEY_6) n = (n + 1) % total;
    if (k == KEY_UP || k == KEY_4) n = (n + total - 1) % total;
  }
  wait_for_key_release(-1);
}

/* Guillermo walks through the abbey: 8 walk, 4 6 turn, EXIT back */
static void final_manuscript(void);
static void walk(void) {
  for (;;) {
    if (cpc_init() || screen_init() || juego_init(image + 0x4000)) { strcpy(status, "no memory for the game"); return; }
    lcd_clear_buf();
    lcd_refresh();
    screen_invalidate();
    int r = juego_paseo();
#ifdef ABADIA47_SIM
    fprintf(stderr, "game ends: %d\n", r);
#endif
    juego_free();
    if (r == JUEGO_FINAL) { final_manuscript(); break; }
    if (r != JUEGO_OTRA) break;
    load_game();                                     /* the game changed its memory: a fresh copy for the next one */
  }
  wait_for_key_release(-1);
  while (!key_empty()) key_pop();
}

/* the final manuscript: the game puts the final tune, text and parchment in place (0x38a7), then shows it;
   that overwrites part of the game's memory, so the game is loaded again afterwards */
static void final_manuscript(void) {
  if (cpc_init() || screen_init()) { strcpy(status, "no memory for the picture"); return; }
  uint8_t *roms = image + 0x4000;
  lcd_clear_buf();
  lcd_refresh();
  int was = screen_get_scale();
  if (was == SCALE_ROOM) screen_scale(SCALE_FULL);
  screen_invalidate();
  musica_init(roms);
  musica_tune(TUNE_FINAL);
  pergamino_muestra(roms, manuscrito_final(roms));
  musica_stop();
  sound_silence();
  screen_scale(was);
  wait_for_key_release(-1);
  while (!key_empty()) key_pop();
  load_game();
}

static int pick_ok;
static int pick_cb(const char *fpath, const char *fname, void *data) {
  (void)fname; (void)data;
  snprintf(path, sizeof path, "%s", fpath);
  pick_ok = load(path);
  return MRET_EXIT;
}

/* ------------------------------------------------------------------ the screen */
static void draw(int ok) {
  lcd_refresh_wait();
  lcd_clear_buf();
  bar("ABADIA47 " PROGRAM_VERSION "  disk check");
  text(4, 26, path, 0);
  text(4, 47, status, 0);
  if (ok) {
    char b[256], h[32];
    sprintf(h, "Phrase %d of %d", frase + 1, FRASES_N);
    text(4, 76, h, 0);
    frase_decode(image + 0x4000, frase, b, sizeof b);
    for (char *c = b; *c; c++)                   /* the game's codes for comma and full stop, in the DMCP font */
      if (*c == '<') *c = ','; else if (*c == '=') *c = '.';
    wrap(97, b, 42);
  } else {
    text(4, 76, "Copy your own game (Amstrad CPC):", 0);
    text(4, 97, "ABADIA.DSK, or ABADIA0.BIN ... ABADIA8.BIN", 0);
    text(4, 118, "to the folder ABADIA47 or the root.", 0);
    text(4, 147, "F1: pick a .dsk. The game is not included.", 0);
  }
  const char *keys[] = { "FILE", ok ? "TITLE" : "", ok ? "MANUS" : "", ok ? "ROOMS" : "", ok ? "PLAY" : "", ok ? "FINAL" : "" };
  lcd_draw_menu_keys(keys);
  lcd_refresh();
}

/* newlib's abort() (pulled in by printf's number code) ends here: back to the calculator */
void _exit(int code) { (void)code; sys_reset(); for (;;) {} }

void program_main(void) {
  menu_lee_config();
  int ok = load_game();
  for (;;) {
    draw(ok);
    if (key_empty()) { sys_timer_start(0, 500); CLR_ST(STAT_RUNNING); sys_sleep(); }
    if (ST(STAT_PGM_END) || ST(STAT_SUSPENDED)) break;
    int k = key_pop();
    if (k < 0) continue;
    if (k == KEY_EXIT) break;
    if (ok && k == KEY_F6) final_manuscript();
    if (k == KEY_1) { sound_mode(sound_get_mode() + 1); snprintf(status, sizeof status, "Sound: %s", sound_mode_name(sound_get_mode())); }
    if (k == KEY_F1) {
      pick_ok = ok;
      file_selection_screen("Pick abadia.dsk", DIR, ".dsk", pick_cb, 0, 0, NULL);
      wait_for_key_release(-1);
      ok = pick_ok;
    }
    if (ok && k == KEY_F2) title();
    if (ok && k == KEY_F3) manuscript();
    if (ok && k == KEY_F4) rooms();
    if (ok && k == KEY_F5) {                         /* the game as the original: title, the manuscript, the abbey */
      title();
      if (!(ST(STAT_PGM_END) || ST(STAT_SUSPENDED))) manuscript();
      if (!(ST(STAT_PGM_END) || ST(STAT_SUSPENDED))) walk();
    }
    if (ok && k == KEY_DOWN) frase = (frase + 1) % FRASES_N;
    if (ok && k == KEY_UP)   frase = (frase + FRASES_N - 1) % FRASES_N;
  }
  free(image);
  cpc_free();
  screen_free();
  juego_free();
  SET_ST(STAT_PGM_END);
}
