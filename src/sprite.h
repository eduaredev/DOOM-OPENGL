#ifndef SPRITE_H
#define SPRITE_H

#include "juego.h"

typedef struct
{
    GLuint tex;
    int w, h;
    int ox, oy;
    int ok;
    int espejo;
} Sprite;

Sprite loadSprite(const char *name, int defOx, int defOy);
Sprite loadSpriteMundo(const char *name);
void cargarRotaciones(const char *prefijo, char cuadro, Sprite out[8]);
void drawPSprite(const Sprite *s, float sx, float sy);
void drawBillboard(const Sprite *s, float x, float y, float z, float escala);

#endif
