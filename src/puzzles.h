#ifndef PUZZLES_H
#define PUZZLES_H

#include "juego.h"

#define LLAVE_ROJA 0
#define LLAVE_AZUL 1
#define LLAVE_AMARILLA 2

void cargarPuzzles(void);
void reiniciarPuzzles(void);
void agregarPlaca(float x, float z);
void agregarAltar(float x, float z);
void agregarPantalla(float x, float z);
void agregarLlave(int color, float x, float z);
void agregarTrampa(int cx, int cz, int ola);
void agregarInterruptor(float x, float z);
void agregarMostrador(float x, float z);
int interruptoresActivos(void);
int totalInterruptores(void);
void fijarCodigo(int a, int b, int c);
void actualizarPuzzles(float dt);
void dibujarPuzzles(void);
void dibujarSpritesPuzzles(void);
void lucesPuzzles(void);
void empujarJugadorPuzzles(void);
const char *textoObjetivoMano(void);
int interactuarMano(void);
const char *textoLeido(void);
int llaveEnMano(void);
const char *nombreLlave(int color);
void colorLlave(int color, float out[3]);
void dibujarPuzzlesMapa(float ox, float oy, float escala, int alto);
void dibujarLlaveCargada(float balanceo, float cant_balanceo);

#endif
