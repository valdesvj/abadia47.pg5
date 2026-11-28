/*
 * ABADIA47 - the game's 320x200 picture on the DM42n's 400x240 LCD. (C) 2026 Victor Valdes - MIT
 *
 *   room  x1.5: the room alone (the play area, 256x160) as 384x240 at (8, 0): the whole LCD (the default)
 *   full  x1.2: the whole picture (with the scoreboard) as 384x240 at (8, 0)
 *   1:1   320x200 at (40, 20), sharp
 *
 * Each ink becomes a grey made of dots (2x2 ordered dither: white, 1 dot in 4, 2, 3, black), fixed to the LCD's
 * pixels so a grey area keeps one even pattern. The four inks of a game palette always get four different greys.
 * Only the lines that changed are sent to the LCD.
 */
#ifndef SCREEN_H
#define SCREEN_H

enum { SCALE_ROOM, SCALE_FULL, SCALE_ONE, SCALE_CNT };

int  screen_init(void);               /* 0 ok, -1 no memory */
void screen_free(void);
void screen_invalidate(void);         /* the next render sends every line */
void screen_scale(int scale);         /* SCALE_ROOM, SCALE_FULL or SCALE_ONE; the next render sends every line */
int  screen_get_scale(void);
int  screen_render(void);             /* cpc_ink to the LCD; returns the lines sent */
void screen_greys(int *levels, int n);/* the grey (0 white - 4 black) of each ink, for the tests */

#endif
