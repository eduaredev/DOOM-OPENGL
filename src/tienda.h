#ifndef TIENDA_H
#define TIENDA_H

#include "juego.h"

#define OBJ_METRALLETA 0
#define OBJ_INVISIBILIDAD 1
#define OBJ_ARMADURA 2
#define OBJ_CURACION 3
#define NUM_OBJETOS 4
#define MONEDAS_INICIALES 80
#define CURACION_SALUD 40
#define MONEDAS_POR_SALA 25

void cargarTienda(void);
void reiniciarTienda(void);
void abrirTienda(void);
void cerrarTienda(void);
int tiendaAbierta(void);
void actualizarTienda(void);
int comprarObjeto(int i);
int tieneObjeto(int i);
void dibujarTienda(void);
void dibujarMostrador3D(float x, float z);

#endif
