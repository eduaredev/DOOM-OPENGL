#ifndef JUEGO_H
#define JUEGO_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <GL/freeglut.h>

#define PI 3.14159265358979f
#define DU (1.0f / 32.0f) // Unidad DOOM, 1 unidad es un pixel, 32 unidades DOOM es 1 unidad
#define ESPACIO 16.0f
#define TECHO 2.0f
#define PARED 4.0f
#define ALTURA_OJO (41.0f * DU)    // Altura del jugador
#define RADIO_JUGADOR (16.0f * DU) // Radio del judador
#define VELOCIDAD_MOV 7.0f
#define VELOCIDAD_GIRO 2.5f
#define SENS_MOUSE 0.004f
#define MOV_VEL_TIC 35.0f

extern int winW, winH;
extern float px, pz, pAngle;
extern int salud;
extern float flashDanio;
extern float tiempoJuego;

float aleatorio(void);
void danarJugador(int danio);
void ataqueJugador(float alcance, int danio, int golpe);

#endif
