#ifndef NIVELES_H
#define NIVELES_H

#include "juego.h"

#define MAX_MAPA_W 32
#define MAX_MAPA_H 32
#define NIVEL_LOBBY 0
#define NIVEL_OSCURO 4
#define NIVEL_JEFE 5

typedef enum
{
    SALA_LOBBY,
    SALA_COMBATE,
    SALA_LLAVES,
    SALA_CODIGO,
    SALA_OSCURA,
    SALA_JEFE
} TipoSala;

typedef struct
{
    const char *nombre;
    const char *objetivo;
    TipoSala tipo;
    float ambiente;
    float niebla;
    int subdivision;
    int linterna;
    int permiteMapa;
    int estiloAbierto;
    float pared[3][3];
    float pisoA[3], pisoB[3], techo[3];
    const char *placas[6];
    const char *mapa[MAX_MAPA_H];
} Nivel;

extern const Nivel niveles[];
extern const int NUM_NIVELES;

extern int nivelActual;
extern const Nivel *nivel;
extern char mapa[MAX_MAPA_H][MAX_MAPA_W + 1];
extern int mapaW, mapaH;
extern int completado[8];
extern int salaTerminada;

void copiarMapa(int n);
void abrirRejas(void);
int celdaDe(float v);
char celda(int cx, int cz);
int esPared(int cx, int cz);
int esPuerta(char c);
int estadoPuerta(char c);
int destinoPuerta(char c);
void colorPuerta(char c, float out[3]);

#endif
