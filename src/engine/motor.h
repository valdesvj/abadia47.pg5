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
} Sprite;

/* a thing of the game with a position and a sprite (EntidadJuego): characters, doors, objects */
typedef struct Entidad {
  int orientacion, posX, posY, altura;
  Sprite *sprite;
} Entidad;

/* as Juego: 8 characters, 7 doors, 8 objects, 2 reflections in the mirror, the lamp's light */
#define SPR_PUERTAS   8
#define SPR_OBJETOS  15
#define SPR_REFLEJOS 23
#define SPR_LUZ      25
#define MAX_SPRITES  26

typedef struct Motor {
  int posXPantalla, posYPantalla, alturaBasePantalla;   /* the room shown, in world coordinates */
  int pantallaIluminada, hayQueRedibujar;
  int numPantalla, oriCamara;
  /* the height grid: 24x24 around the room; < 0x10 a height, 0x10 / 0x20 a character there */
  uint8_t bufAlturas[24][24];
  int minPosX, minPosY, minAltura;
  int bufCalculoAvance[4][4];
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

/* the height grid */
void rejilla_rellena(Entidad *e);
int  rejilla_pos(int posX, int posY, int *rx, int *ry);
int  rejilla_central(Entidad *e, int *rx, int *ry);
int  rejilla_avance(Entidad *e, int enDesnivel, int *dif1, int *dif2, int *avX, int *avY);

/* sprites */
void sprite_prepara_cambio(Sprite *s);
void sprites_mezcla(Sprite **sprites, int num);
int  sprites_init(void);         /* the mixing buffer (heap); 0 ok */
void sprites_free(void);

#endif
