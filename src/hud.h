#ifndef HUD_H
#define HUD_H

#include "juego.h"

typedef struct
{
    const char *mensaje;
    float tiempoMensaje;
    float tiempoIntro;
    float fundido;
    float flashBonus;
    float mapaVisible;
    float mapaEspera;
    float invisibleRestante;
    float invisibleEspera;
    float tiempoMuerte;
    float ralentizarRestante;
    float ralentizarEspera;
    float tiempoVictoria;
} EstadoHUD;

void iniciar2D(void);
void terminar2D(void);
int anchoTexto(const char *s, void *fuente);
void texto(int x, int y, const char *s, void *fuente);
void textoColor(int x, int y, const char *s, void *fuente, float r, float g, float b);
void textoCentrado(int y, const char *s, void *fuente, float r, float g, float b);
void capa(float r, float g, float b, float a);
void textoCentradoEn(int cx, int y, const char *s, void *fuente, float r, float g, float b);
void textoParrafo(int cx, int y, const char *s, int anchoMax);
void dibujarHUD(const EstadoHUD *e);

#endif
