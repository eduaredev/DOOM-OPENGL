#ifndef JUEGO_H
#define JUEGO_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <GL/freeglut.h>

#define PI 3.14159265358979f
#define DU (1.0f / 32.0f)
#define CELDA 2.0f
#define PARED 4.0f
#define ALTURA_OJO (41.0f * DU)
#define RADIO_JUGADOR (16.0f * DU)
#define VELOCIDAD_MOV 7.0f
#define VELOCIDAD_GIRO 2.5f
#define SENS_MOUSE 0.004f
#define MOV_VEL_TIC 35.0f
#ifndef ACCESO_LIBRE_JEFE
#define ACCESO_LIBRE_JEFE 0
#endif

extern int winW, winH;
extern float px, pz, pAngle;
extern int salud;
extern float flashDanio;
extern float tiempoJuego;
extern int monedas;

float aleatorio(void);
void danarJugador(int danio);
void ataqueJugador(float alcance, int danio, int golpe);
void usarMano(void);
void mostrarMensaje(const char *m);
void completarSala(const char *m);
int jugadorInvisible(void);
int jugadorOculto(void);
int jugadorEnOscuridadTotal(void);
void castigoAltares(void);
void enemigoSoltoLlave(int color, float x, float z);

#endif
