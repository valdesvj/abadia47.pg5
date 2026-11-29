/*
 * ABADIA47 - the scoreboard and the phrases. C translation of VIGASOCO's Abadia driver (Marcador, GestorFrases) by
 * Manuel Abadia - VIGASOCO's licence (LICENSE).
 */
#ifndef ABADIA_MARCADOR_H
#define ABADIA_MARCADOR_H

#define SFX_HABLA_ID 7               /* musica.h SFX_HABLA: the sound of a phrase being said */
#define SFX_AVISO_ID 9               /* musica.h SFX_AVISO: the Abbot knocking (VIGASOCO "Aporrear") */

void marcador_dibuja(void);
void marcador_muestra_dia(void);
void marcador_avanza_momento(void);
void marcador_scroll_momento(void);
void marcador_paleta(void);
void marcador_reinicia_hora(void);
void marcador_decrementa_obsequium(int n);
void marcador_dibuja_objetos(int objetos, int mascara);
void marcador_limpia_frases(void);
void marcador_caracter(int c, int x, int y, int tinta, int fondo);
void frases_init(void);

#endif
