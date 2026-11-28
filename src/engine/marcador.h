/*
 * ABADIA47 - the scoreboard (the day, the hour scrolling in, the obsequium, the objects carried) and the monks'
 * phrases scrolling through it.
 * C translation of VIGASOCO's Abadia driver (Marcador, GestorFrases) by Manuel Abadia - VIGASOCO's licence
 * (LICENSE). The phrases are decoded from the player's disk (frases.c).
 */
#ifndef ABADIA_MARCADOR_H
#define ABADIA_MARCADOR_H

void marcador_dibuja(void);                          /* the scoreboard's picture */
void marcador_limpia_area(void);
void marcador_limpia_area_frases(void);
void marcador_dibuja_objetos(int objetos, int mascara);
void marcador_muestra_dia_y_momento(void);
void marcador_avanza_momento_dia(void);
void marcador_scroll_momento_dia(void);
void marcador_decrementa_obsequium(int unidades);
void marcador_imprime_caracter(int c, int x, int y, int colorTexto, int colorFondo);
void marcador_imprime(const char *s, int x, int y, int colorTexto, int colorFondo);
void marcador_rect(int x, int y, int w, int h, int ink);

/* GestorFrases */
extern int mostrandoFrase;                           /* a phrase is going through the scoreboard */
void frases_inicia(void);
void frases_muestra(int n);                          /* unless another is showing */
void frases_muestra_ya(int n);                       /* stopping the one showing */
void frases_actualiza_estado(void);
void frases_procesa(void);                           /* at each of the game's 300 Hz interrupts */

#endif
