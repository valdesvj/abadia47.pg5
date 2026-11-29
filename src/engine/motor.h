/*
 * ABADIA47 - the graphics engine: which room the camera shows, the camera's turn, the height grid, the sprites.
 * C translation of VIGASOCO's Abadia driver (MotorGrafico, RejillaPantalla, TransformacionesCamara, EntidadJuego,
 * Sprite, MezcladorSprites) by Manuel Abadia - VIGASOCO's licence (LICENSE).
 */
#ifndef ABADIA_MOTOR_H
#define ABADIA_MOTOR_H
#include <stdint.h>

enum { DERECHA, ABAJO, IZQUIERDA, ARRIBA };          /* +x, -y, -x, +y */

typedef struct Sprite {
  int esVisible, haCambiado, seHaProcesado, desaparece;
  int profundidad;                 /* depth (screen y), to sort the drawing */
  int posXPant, posYPant;          /* on screen: x in 4-pixel units, y in pixels (the play area starts at 40) */
  int oldPosXPant, oldPosYPant;
  int ancho, alto;                 /* width in 4-pixel units, height in pixels */
  int despGfx;                     /* its graphics in the game's memory (Amstrad mode 1 bytes) */
  int oldAncho, oldAlto;
  int posXTile, posYTile, anchoFinal, altoFinal;     /* the area redrawn, widened to whole tiles */
  int despBuffer;                  /* its place in the mixing buffer */
  int posXLocal, posYLocal;        /* in the camera's coordinates */
  struct PersonajeIA *monje;       /* a monk: its face over its habit (ia.c) */
  int luz;                         /* the lamp's light: it darkens what is outside it (SpriteLuz) */
} Sprite;

void sprites_luz_ajusta(Sprite *luz, const Sprite *adso, int flipX);   /* the light around Adso */

/* a thing of the game with a position and a sprite (EntidadJuego): characters, doors, objects */
typedef struct Entidad {
  int orientacion, posX, posY, altura;
  Sprite *sprite;
} Entidad;

#define MAX_SPRITES 28        /* 8 characters, 7 doors, 8 objects, 2 reflections, the light */

/* a height grid: 24x24 around a room; < 0x10 a height, 0x10 / 0x20 a character there; the path finder uses
   bits 6 and 7 while it searches (RejillaPantalla) */
typedef struct Rejilla {
  uint8_t bufAlturas[24][24];
  int minPosX, minPosY, minAltura;
  int bufCalculoAvance[4][4];
} Rejilla;

typedef struct Motor {
  Sprite *luz; int luzVisible;    /* the lamp's light sprite; Adso is seen with the lamp */
  int posXPantalla, posYPantalla, alturaBasePantalla;   /* the room shown, in world coordinates */
  int pantallaIluminada, hayQueRedibujar;
  int numPantalla, oriCamara;
  Rejilla rejilla;                  /* the grid of the room shown */
  Sprite *sprites[MAX_SPRITES];
  int numSprites;
} Motor;

extern Motor motor;
extern const int tablaDespOri[4][2];

int  motor_init(uint8_t *roms);      /* 0 ok, -1 no memory */
int  motor_altura_base_planta(int altura);
int  motor_planta(int alturaBase);
int  motor_orientacion_camara(int orientacion);
/* the entity's screen position if the camera sees it; -1 if not, else its depth */
int  motor_coord_camara(Entidad *e, int *posXPant, int *posYPant);
/* the room the followed entity is in; 1 if it changed (heights filled, entities to be updated by the caller) */
int  motor_cambio_pantalla(Entidad *seguido, int forzar);
void motor_dibuja_pantalla(void);
void motor_dibuja_sprites(void);

/* a height grid */
void rejilla_rellena(Rejilla *r, Entidad *e);
int  rejilla_pos(Rejilla *r, int posX, int posY, int *rx, int *ry);
int  rejilla_central(Rejilla *r, Entidad *e, int *rx, int *ry);
int  rejilla_avance(Rejilla *r, Entidad *e, int enDesnivel, int *dif1, int *dif2, int *avX, int *avY);
int  rejilla_avance_ini(Rejilla *r, Entidad *e, int ini, int enDesnivel, int *dif1, int *dif2, int *avX, int *avY);

/* sprites */
void sprite_prepara_cambio(Sprite *s);
void sprites_mezcla(Sprite **sprites, int num);
int  sprites_init(void);         /* the mixing buffer (heap); 0 ok */
void sprites_free(void);

#endif
