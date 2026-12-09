#ifndef INTRO_H
#define INTRO_H

#include "juego.h"

#define DURACION_INTRO 30.0f
#define DURACION_FINAL 30.0f

void iniciarIntro(void);
int actualizarIntro(float dt);
void saltarIntro(void);
void dibujarIntro(void);
void iniciarFinal(void);
int actualizarFinal(float dt);
void saltarFinal(void);
void dibujarFinal(void);

#endif
