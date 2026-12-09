#ifndef INTRO_H
#define INTRO_H

#include "juego.h"

#define DURACION_INTRO 30.0f

void iniciarIntro(void);
int actualizarIntro(float dt);
void saltarIntro(void);
void dibujarIntro(void);

#endif
