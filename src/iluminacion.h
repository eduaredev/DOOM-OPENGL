#ifndef ILUMINACION_H
#define ILUMINACION_H

#include "juego.h"

extern float luzAmbiente;

void limpiarLuces(void);
void agregarLuz(float x, float y, float z, float r, float g, float b, float radio, float intensidad);
void configurarLinterna(int activa, float x, float y, float z, float dx, float dy, float dz);
void luzEn(float x, float y, float z, float nx, float ny, float nz, float ox, float oz, float out[3]);
void luzSinSombra(float x, float y, float z, float nx, float ny, float nz, float out[3]);
void colorIluminado(float r, float g, float b, const float luz[3]);
void colorSprite(float x, float y, float z);

#endif
