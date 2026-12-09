#ifndef JEFE_H
#define JEFE_H

#include "juego.h"

#define JEFE_VIDA 1000

typedef enum
{
    FASE_RAYOS,
    FASE_OSCURIDAD,
    FASE_INVOCACION,
    FASE_FURIA,
    FASE_MUERTE
} FaseJefe;

typedef enum
{
    EXP_NEUTRAL,
    EXP_FELIZ,
    EXP_TRISTE,
    EXP_ENOJADO
} Expresion;

void cargarJefe(void);
void reiniciarJefe(void);
void colocarJefe(float x, float z);
void agregarAparicionJefe(float x, float z);
void agregarCuraJefe(float x, float z);
int jefePresente(void);
int jefeDerrotado(void);
int jefeOscuridad(void);
int jefeEscudo(void);
FaseJefe jefeFase(void);
float jefeVidaFraccion(void);
const char *nombreFaseJefe(void);
void actualizarJefe(float dt);
void dibujarJefe(void);
void lucesJefe(void);
float rayoJefe(float ox, float oz, float dx, float dz, float maxd);
void danarJefe(int danio);
void empujarJugadorJefe(void);
void posicionJefe(float *x, float *y, float *z, float *angulo);
void fijarExpresionManual(int expresion);
int expresionJefe(void);
const char *nombreExpresionJefe(void);
void dibujarCabezaFinal(float explosion, float grietas, float t);

#endif
