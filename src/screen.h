/*
 * ABADIA47 - the game's 320x200 picture on the DM42n's 400x240 LCD, 1:1 at (40, 20). (C) 2026 Victor Valdes - MIT
 *
 * Each ink becomes a grey made of dots (2x2 ordered dither: white, 1 dot in 4, 2, 3, black), fixed to the LCD's
 * pixels so a grey area keeps one even pattern. The four inks of a game palette always get four different greys.
 * Only the lines that changed are sent to the LCD.
 */
#ifndef SCREEN_H
#define SCREEN_H

#define SCR_X 40
#define SCR_Y 20

int  screen_init(void);               /* 0 ok, -1 no memory */
void screen_free(void);
void screen_invalidate(void);         /* the next render sends every line */
int  screen_render(void);             /* cpc_ink to the LCD; returns the lines sent */
void screen_greys(int *levels, int n);/* the grey (0 white - 4 black) of each ink, for the tests */

#endif
