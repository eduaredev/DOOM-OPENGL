#ifndef OBJETOS_H
#define OBJETOS_H

#include "juego.h"

typedef enum
{
    LAMPARA_ALTA,
    LAMPARA_COLUMNA
} TipoLampara;

typedef enum
{
    BOTIQUIN_CHICO,
    BOTIQUIN_GRANDE
} TipoBotiquin;

typedef enum
{
    EF_HUMO,
    EF_SANGRE
} TipoEfecto;

void cargarObjetos(void);
void reiniciarObjetos(void);
void agregarLampara(TipoLampara tipo, float x, float z);
void agregarBarril(float x, float z);
void crearEfecto(TipoEfecto tipo, float x, float y, float z);
void explotarBarril(int i);
float rayoBarriles(float ox, float oz, float dx, float dz, float maxd, int *golpeado);
void actualizarObjetos(float tics);
void dibujarObjetos(void);
void empujarJugadorObjetos(void);
void lucesObjetos(void);
void agregarBotiquin(TipoBotiquin tipo, float x, float z);
void recogerBotiquines(void);

#endif
