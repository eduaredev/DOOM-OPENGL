#ifndef ARMA_H
#define ARMA_H

#include "juego.h"

#define CARGADOR 12
#define CARGADOR_METRALLETA 50
#define CALOR_POR_DISPARO (1.0f / 30.0f)
#define ENFRIADO_POR_SEGUNDO 0.3f
#define ENFRIAMIENTO_METRALLETA 7.0f
#define T_BAJAR 0.25f
#define T_CAMBIO 0.35f
#define T_SUBIR 0.25f

typedef enum
{
    ARMA_PISTOLA,
    ARMA_MANO,
    ARMA_LINTERNA,
    ARMA_METRALLETA
} TipoArma;

extern int balas;
extern int balasMetralleta;
extern TipoArma armaActual;

void cargarArma(void);
void tickWeapon(float tics, int fireHeld);
void tickRecarga(float dt);
void iniciarRecarga(void);
void cambiarArma(TipoArma arma);
void alternarArma(void);
int armaFogonazo(void);
float calorMetralleta(void);
float enfriamientoMetralleta(void);
void forzarLinterna(int activar);
void reiniciarArmas(void);
void alternarLinterna(void);
int linternaEncendida(void);
void activarLuzTactica(int activar);
int luzTacticaActiva(void);
void dibujarArma(float balanceo, float cant_balanceo);

#endif
