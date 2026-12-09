#ifndef ENEMIGOS_H
#define ENEMIGOS_H

#include "juego.h"

typedef enum
{
    ET_ZOMBIE,
    ET_IMP,
    ET_ACECHADOR
} TipoEnemigo;

typedef enum
{
    E_QUIETO,
    E_PERSEGUIR,
    E_ATACAR,
    E_DOLOR,
    E_MURIENDO,
    E_MUERTO
} EstadoEnemigo;

typedef struct
{
    TipoEnemigo tipo;
    float x, z, ang;
    EstadoEnemigo estado;
    float tics;
    int cuadro, paso, vida;
    float ticsCaminar, luzDisparo;
    float inicioX, inicioZ, espera;
    int llave;
    float escala;
} Enemigo;

void cargarEnemigos(void);
void reiniciarEnemigos(void);
void agregarEnemigo(TipoEnemigo tipo, float x, float z);
void agregarGuardian(float x, float z, int llave);
void actualizarEnemigos(float tics, float dt);
void dibujarEnemigos(void);
void danarEnemigo(int i, int danio);
void despertarEnemigos(float x, float z, float radio);
void danioRadialEnemigos(float x, float z, float radio);
float rayoEnemigos(float ox, float oz, float dx, float dz, float maxd, int *golpeado);
void empujarJugadorEnemigos(void);
int enemigosVivos(void);
int enemigosTotales(void);
Enemigo *obtenerEnemigo(int i);
void lucesEnemigos(void);
void acelerarAcechador(void);
float distanciaAcechador(void);

#endif
