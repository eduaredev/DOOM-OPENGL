#ifndef ESCENARIO_H
#define ESCENARIO_H

#include "juego.h"

void dibujartyp(void);
void dibujarporsegmentos(float ax, float az, float bx, float bz, int r, int g, int b);
void dibujarParedes(void);
void colisionBordes(float *x, float *z, float radio);
float distanciaPared(float x, float z, float dx, float dz);

#endif
