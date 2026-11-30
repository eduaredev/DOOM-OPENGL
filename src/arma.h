#ifndef ARMA_H
#define ARMA_H

#include "juego.h"

#define CARGADOR 12
#define T_BAJAR 0.25f
#define T_CAMBIO 0.35f
#define T_SUBIR 0.25f

typedef enum
{
    ARMA_PISTOLA,
    ARMA_MANO
} TipoArma;

extern int balas;
extern TipoArma armaActual;

void cargarArma(void);
void tickWeapon(float tics, int fireHeld);
void tickRecarga(float dt);
void iniciarRecarga(void);
void cambiarArma(TipoArma arma);
void alternarArma(void);
int armaFogonazo(void);
void dibujarArma(float balanceo, float cant_balanceo);

#endif
