#ifndef ESCENARIO_H
#define ESCENARIO_H

#include "juego.h"

void dibujartyp(void);
void dibujarporsegmentos(float ax, float az, float bx, float bz, int r, int g, int b);
void dibujarParedes(void);
void colisionBordes(float *x, float *z, float radio);
float distanciaPared(float x, float z, float dx, float dz);
float rayoPared(float x, float z, float dx, float dz, float maxd, int *cx, int *cz);
int lineaDeVista(float x0, float z0, float x1, float z1);
void dibujarDigito(float cx, float cy, float cz, float rx, float rz, float tam, int d);

#endif
