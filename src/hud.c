#include "hud.h"
#include "jefe.h"
#include "niveles.h"
#include "arma.h"
#include "enemigos.h"
#include "puzzles.h"
#include "tienda.h"

static void aLatin1(const char *s, char *out, int max);
void iniciar2D(void);
void terminar2D(void);
int anchoTexto(const char *s, void *fuente);
void textoColor(int x, int y, const char *s, void *fuente, float r, float g, float b);
void texto(int x, int y, const char *s, void *fuente);
void textoCentrado(int y, const char *s, void *fuente, float r, float g, float b);
void textoCentradoEn(int cx, int y, const char *s, void *fuente, float r, float g, float b);
static int agregarPalabra(char *dest, int largoDest, const char *palabra, int largo, int max);
void textoParrafo(int cx, int y, const char *s, int anchoMax);
static void rectangulo(float x0, float y0, float x1, float y1, float r, float g, float b, float a);
void capa(float r, float g, float b, float a);
static void dibujarPanel(const char *t);
static void dibujarMapa(float segundos);
void dibujarHUD(const EstadoHUD *e);
static void dibujarRalentizar(float restante);
static void dibujarBarraJefe(const EstadoHUD *e);
static void dibujarVictoria(float t);

static void aLatin1(const char *s, char *out, int max)
{
    int n = 0;
    const unsigned char *u = (const unsigned char *)s;
    while (*u && n < max - 1)
    {
        if ((u[0] == 0xC2 || u[0] == 0xC3) && u[1])
        {
            out[n++] = (char)(u[0] == 0xC2 ? u[1] : u[1] + 0x40);
            u += 2;
        }
        else
            out[n++] = (char)*u++;
    }
    out[n] = 0;
}

void iniciar2D(void)
{
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, winW, 0, winH);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
}

void terminar2D(void)
{
    glEnable(GL_DEPTH_TEST);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

int anchoTexto(const char *s, void *fuente)
{
    char buf[256];
    aLatin1(s, buf, sizeof buf);
    return glutBitmapLength(fuente, (const unsigned char *)buf);
}

void textoColor(int x, int y, const char *s, void *fuente, float r, float g, float b)
{
    char buf[256];
    aLatin1(s, buf, sizeof buf);
    glColor3f(0, 0, 0);
    glRasterPos2i(x + 2, y - 2);
    glutBitmapString(fuente, (const unsigned char *)buf);
    glColor3f(r, g, b);
    glRasterPos2i(x, y);
    glutBitmapString(fuente, (const unsigned char *)buf);
}

void texto(int x, int y, const char *s, void *fuente)
{
    textoColor(x, y, s, fuente, 1, 1, 1);
}

void textoCentrado(int y, const char *s, void *fuente, float r, float g, float b)
{
    textoColor((winW - anchoTexto(s, fuente)) / 2, y, s, fuente, r, g, b);
}

void textoCentradoEn(int cx, int y, const char *s, void *fuente, float r, float g, float b)
{
    textoColor(cx - anchoTexto(s, fuente) / 2, y, s, fuente, r, g, b);
}

static int agregarPalabra(char *dest, int largoDest, const char *palabra, int largo, int max)
{
    int n = largoDest;
    if (n > 0 && n < max - 1)
        dest[n++] = ' ';
    while (largo-- > 0 && n < max - 1)
        dest[n++] = *palabra++;
    dest[n] = 0;
    return n;
}

void textoParrafo(int cx, int y, const char *s, int anchoMax)
{
    char linea[160], prueba[160];
    int nLinea = 0;
    const char *p = s;
    linea[0] = 0;
    while (*p)
    {
        const char *fin = p;
        int largo, nPrueba;
        while (*fin && *fin != ' ')
            fin++;
        largo = (int)(fin - p);
        memcpy(prueba, linea, (size_t)nLinea + 1);
        nPrueba = agregarPalabra(prueba, nLinea, p, largo, (int)sizeof prueba);
        if (nLinea > 0 && anchoTexto(prueba, GLUT_BITMAP_HELVETICA_12) > anchoMax)
        {
            textoCentradoEn(cx, y, linea, GLUT_BITMAP_HELVETICA_12, 0.85f, 0.85f, 0.85f);
            y -= 16;
            linea[0] = 0;
            nLinea = agregarPalabra(linea, 0, p, largo, (int)sizeof linea);
        }
        else
        {
            memcpy(linea, prueba, (size_t)nPrueba + 1);
            nLinea = nPrueba;
        }
        p = *fin ? fin + 1 : fin;
    }
    if (nLinea > 0)
        textoCentradoEn(cx, y, linea, GLUT_BITMAP_HELVETICA_12, 0.85f, 0.85f, 0.85f);
}

static void rectangulo(float x0, float y0, float x1, float y1, float r, float g, float b, float a)
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(r, g, b, a);
    glBegin(GL_QUADS);
    glVertex2f(x0, y0);
    glVertex2f(x1, y0);
    glVertex2f(x1, y1);
    glVertex2f(x0, y1);
    glEnd();
    glDisable(GL_BLEND);
}

void capa(float r, float g, float b, float a)
{
    if (a <= 0)
        return;
    rectangulo(0, 0, (float)winW, (float)winH, r, g, b, a > 1 ? 1 : a);
}

static void dibujarPanel(const char *t)
{
    char linea[160];
    int lineas = 0, i, y, maxAncho = 0, n;
    const char *p = t;
    while (*p)
    {
        n = 0;
        while (p[n] && p[n] != '\n')
            n++;
        if (n > 159)
            n = 159;
        memcpy(linea, p, n);
        linea[n] = 0;
        if (anchoTexto(linea, GLUT_BITMAP_HELVETICA_18) > maxAncho)
            maxAncho = anchoTexto(linea, GLUT_BITMAP_HELVETICA_18);
        lineas++;
        p += n;
        if (*p)
            p++;
    }
    y = winH / 2 + lineas * 13;
    rectangulo((winW - maxAncho) / 2.0f - 30, y + 30.0f, (winW + maxAncho) / 2.0f + 30, y - lineas * 26 - 20.0f, 0.08f, 0.06f, 0.04f, 0.9f);
    rectangulo((winW - maxAncho) / 2.0f - 30, y + 30.0f, (winW + maxAncho) / 2.0f + 30, y + 26.0f, 0.9f, 0.75f, 0.4f, 1);
    p = t;
    for (i = 0; i < lineas; i++)
    {
        n = 0;
        while (p[n] && p[n] != '\n')
            n++;
        if (n > 159)
            n = 159;
        memcpy(linea, p, n);
        linea[n] = 0;
        if (i == 0)
            textoCentrado(y - i * 26, linea, GLUT_BITMAP_HELVETICA_18, 1.0f, 0.8f, 0.4f);
        else
            textoCentrado(y - i * 26, linea, GLUT_BITMAP_HELVETICA_18, 0.95f, 0.92f, 0.85f);
        p += n;
        if (*p)
            p++;
    }
    textoCentrado(y - lineas * 26 - 8, "(aléjate para cerrar)", GLUT_BITMAP_HELVETICA_12, 0.6f, 0.6f, 0.6f);
}

static void dibujarMapa(float segundos)
{
    int x, z;
    char buf[96];
    float esc = fminf((float)(winH - 120) / mapaH, (float)(winW - 80) / mapaW);
    float ox = (winW - mapaW * esc) / 2, oy = 60, fx = sinf(pAngle), fz = -cosf(pAngle);
    capa(0, 0, 0, 0.8f);
    glBegin(GL_QUADS);
    for (z = 0; z < mapaH; z++)
        for (x = 0; x < mapaW; x++)
        {
            char c = mapa[z][x];
            if (!esPared(x, z))
                continue;
            if (esPuerta(c))
            {
                float col[3];
                colorPuerta(c, col);
                glColor3fv(col);
            }
            else
                glColor3f(0.55f, 0.35f, 0.2f);
            glVertex2f(ox + x * esc, winH - (oy + z * esc));
            glVertex2f(ox + (x + 1) * esc, winH - (oy + z * esc));
            glVertex2f(ox + (x + 1) * esc, winH - (oy + (z + 1) * esc));
            glVertex2f(ox + x * esc, winH - (oy + (z + 1) * esc));
        }
    glEnd();
    dibujarPuzzlesMapa(ox, oy, esc, winH);
    glColor3f(1, 1, 1);
    glLineWidth(3);
    glBegin(GL_LINES);
    glVertex2f(ox + px / CELDA * esc, winH - (oy + pz / CELDA * esc));
    glVertex2f(ox + (px + fx * 1.6f) / CELDA * esc, winH - (oy + (pz + fz * 1.6f) / CELDA * esc));
    glEnd();
    glPointSize(11);
    glBegin(GL_POINTS);
    glVertex2f(ox + px / CELDA * esc, winH - (oy + pz / CELDA * esc));
    glEnd();
    glLineWidth(1);
    glPointSize(1);
    snprintf(buf, sizeof buf, "MAPA - %s  (se cierra en %d s)", nivel->nombre, (int)ceilf(segundos));
    textoCentrado(winH - 35, buf, GLUT_BITMAP_HELVETICA_18, 1, 0.85f, 0.4f);
}

void dibujarHUD(const EstadoHUD *e)
{
    char buf[128];
    const char *aviso;
    int vivos = enemigosVivos(), llave = llaveEnMano();
    iniciar2D();

    if (e->invisibleRestante > 0)
        capa(0.1f, 0.15f, 0.35f, 0.18f);
    capa(1, 0, 0, flashDanio);
    if (distanciaAcechador() >= 0 && distanciaAcechador() < 8.0f)
        capa(0.6f, 0, 0, (1.0f - distanciaAcechador() / 8.0f) * 0.28f * (0.55f + 0.45f * sinf(tiempoJuego * 9.0f)));
    capa(1.0f, 0.85f, 0.2f, e->flashBonus);
    if (e->ralentizarRestante > 0)
        dibujarRalentizar(e->ralentizarRestante);

    if (e->mapaVisible > 0)
        dibujarMapa(e->mapaVisible);
    else
    {
        glColor3f(1, 1, 1);
        glBegin(GL_LINES);
        glVertex2f(winW / 2 - 7.0f, winH / 2.0f);
        glVertex2f(winW / 2 - 2.0f, winH / 2.0f);
        glVertex2f(winW / 2 + 2.0f, winH / 2.0f);
        glVertex2f(winW / 2 + 7.0f, winH / 2.0f);
        glVertex2f(winW / 2.0f, winH / 2 - 7.0f);
        glVertex2f(winW / 2.0f, winH / 2 - 2.0f);
        glVertex2f(winW / 2.0f, winH / 2 + 2.0f);
        glVertex2f(winW / 2.0f, winH / 2 + 7.0f);
        glEnd();
    }

    rectangulo(0, 0, (float)winW, 48, 0, 0, 0, 0.45f);
    snprintf(buf, sizeof buf, "SALUD %d%%", salud);
    if (salud < 26)
        textoColor(20, 18, buf, GLUT_BITMAP_HELVETICA_18, 1, 0.25f, 0.2f);
    else
        texto(20, 18, buf, GLUT_BITMAP_HELVETICA_18);
    if (armaActual == ARMA_PISTOLA)
        snprintf(buf, sizeof buf, "[1] PISTOLA  %d/%d", balas, CARGADOR);
    else if (armaActual == ARMA_MANO)
        snprintf(buf, sizeof buf, "[2] MANO");
    else if (armaActual == ARMA_METRALLETA)
        snprintf(buf, sizeof buf, "[3] METRALLETA  %d/%d", balasMetralleta, CARGADOR_METRALLETA);
    else
        snprintf(buf, sizeof buf, "[F] LUZ %s  (sin balas)", linternaEncendida() ? "ON" : "OFF");
    if (armaActual == ARMA_METRALLETA && enfriamientoMetralleta() > 0)
    {
        snprintf(buf, sizeof buf, "[3] SOBRECALENTADA %d s", (int)ceilf(enfriamientoMetralleta()));
        textoColor(winW / 2 - 90, 18, buf, GLUT_BITMAP_HELVETICA_18, 1, 0.3f, 0.2f);
    }
    else
        texto(winW / 2 - 90, 18, buf, GLUT_BITMAP_HELVETICA_18);
    if (armaActual == ARMA_METRALLETA)
    {
        float c = calorMetralleta(), x0 = winW / 2 - 90.0f;
        rectangulo(x0, 6, x0 + 170, 11, 0.2f, 0.2f, 0.2f, 0.8f);
        rectangulo(x0, 6, x0 + 170 * c, 11, 1.0f, 1.0f - c * 0.8f, 0.1f, 0.95f);
    }
    if (llave >= 0)
    {
        float c[3];
        colorLlave(llave, c);
        snprintf(buf, sizeof buf, "Llave %s", nombreLlave(llave));
        textoColor(winW / 2 + 110, 18, buf, GLUT_BITMAP_HELVETICA_18, c[0], c[1], c[2]);
    }
    if (!nivel->permiteMapa)
        textoColor(winW - 170, 18, "SIN MAPA", GLUT_BITMAP_HELVETICA_18, 0.6f, 0.6f, 0.6f);
    else if (e->mapaEspera <= 0)
        textoColor(winW - 170, 18, "MAPA [M] LISTO", GLUT_BITMAP_HELVETICA_18, 0.4f, 1, 0.5f);
    else
    {
        snprintf(buf, sizeof buf, "MAPA en %ds", (int)ceilf(e->mapaEspera));
        textoColor(winW - 170, 18, buf, GLUT_BITMAP_HELVETICA_18, 0.6f, 0.6f, 0.6f);
    }

    rectangulo(0, 48, (float)winW, 72, 0, 0, 0, 0.3f);
    snprintf(buf, sizeof buf, "MONEDAS %d", monedas);
    textoColor(20, 55, buf, GLUT_BITMAP_HELVETICA_12, 1, 0.85f, 0.3f);
    if (tieneObjeto(OBJ_ARMADURA))
        textoColor(140, 55, "ARMADURA DE PLASMA (daño a la mitad)", GLUT_BITMAP_HELVETICA_12, 0.4f, 0.7f, 1);
    if (tieneObjeto(OBJ_INVISIBILIDAD))
    {
        if (e->invisibleRestante > 0)
            snprintf(buf, sizeof buf, "[V] INVISIBLE %d s", (int)ceilf(e->invisibleRestante));
        else if (e->invisibleEspera > 0)
            snprintf(buf, sizeof buf, "[V] INVISIBILIDAD en %d s", (int)ceilf(e->invisibleEspera));
        else
            snprintf(buf, sizeof buf, "[V] INVISIBILIDAD LISTA");
        textoColor(winW - 230, 55, buf, GLUT_BITMAP_HELVETICA_12, 0.6f, 0.75f, 1);
    }
    textoColor(20, winH - 30, nivel->nombre, GLUT_BITMAP_HELVETICA_18, 1, 0.8f, 0.4f);
    if (salaTerminada && nivel->tipo != SALA_LOBBY && nivel->tipo != SALA_OSCURA)
        textoColor(20, winH - 52, "Completada: busca la salida (puerta verde)", GLUT_BITMAP_HELVETICA_12, 0.4f, 1, 0.5f);
    else
        texto(20, winH - 52, nivel->objetivo, GLUT_BITMAP_HELVETICA_12);
    if (totalInterruptores() > 0 && nivel->tipo == SALA_OSCURA)
    {
        snprintf(buf, sizeof buf, "INTERRUPTORES %d/%d", interruptoresActivos(), totalInterruptores());
        textoColor(winW - 230, winH - 54, buf, GLUT_BITMAP_HELVETICA_18, 0.4f, 1, 0.5f);
    }
    if (distanciaAcechador() >= 0 && distanciaAcechador() < 8.0f)
        textoCentrado(winH - 90, "Algo se acerca...", GLUT_BITMAP_HELVETICA_18, 1, 0.3f, 0.25f);
    if (armaActual == ARMA_LINTERNA && !linternaEncendida())
        textoCentrado(winH - 115, "Luz apagada: te ocultas en la oscuridad", GLUT_BITMAP_HELVETICA_12, 0.6f, 0.7f, 0.9f);
    if (nivel->tipo == SALA_JEFE)
        dibujarBarraJefe(e);
    if (vivos > 0)
    {
        snprintf(buf, sizeof buf, "ENEMIGOS %d", vivos);
        textoColor(winW - 160, winH - 30, buf, GLUT_BITMAP_HELVETICA_18, 1, 0.5f, 0.4f);
    }
    if (nivel->tipo == SALA_LOBBY)
    {
        snprintf(buf, sizeof buf, "Salas: %s %s %s %s",
                 completado[1] ? "[1 OK]" : "[1]", completado[2] ? "[2 OK]" : "[2]",
                 completado[3] ? "[3 OK]" : "[3]", completado[4] ? "[4 OK]" : "[4]");
        texto(winW - 300, winH - 30, buf, GLUT_BITMAP_HELVETICA_18);
    }

    if (e->mapaVisible <= 0 && !textoLeido() && !tiendaAbierta())
    {
        aviso = textoObjetivoMano();
        if (aviso)
        {
            if (armaActual == ARMA_MANO || armaActual == ARMA_LINTERNA)
                snprintf(buf, sizeof buf, "[ESPACIO] %s", aviso);
            else
                snprintf(buf, sizeof buf, "%s  -  cambia a la MANO [2]", aviso);
            textoCentrado(winH / 2 - 60, buf, GLUT_BITMAP_HELVETICA_18, 1, 1, 0.6f);
        }
    }
    if (e->tiempoIntro > 0 && !textoLeido())
    {
        textoCentrado(winH / 2 + 140, nivel->nombre, GLUT_BITMAP_TIMES_ROMAN_24, 1, 0.75f, 0.3f);
        textoCentrado(winH / 2 + 110, nivel->objetivo, GLUT_BITMAP_HELVETICA_18, 0.9f, 0.9f, 0.9f);
    }
    if (e->tiempoMensaje > 0)
        textoCentrado(winH / 2 + 80, e->mensaje, GLUT_BITMAP_HELVETICA_18, 1, 0.9f, 0.5f);
    if (textoLeido())
        dibujarPanel(textoLeido());

    if (e->tiempoMuerte > 0)
    {
        float k = 1.0f - e->tiempoMuerte / 3.0f;
        capa(0.5f, 0.0f, 0.0f, 0.35f + 0.4f * k);
        textoCentrado(winH / 2 + 20, "HAS MUERTO", GLUT_BITMAP_TIMES_ROMAN_24, 1, 0.25f, 0.2f);
        if (nivel->tipo == SALA_JEFE)
            textoCentrado(winH / 2 - 15, "Reintentas la pelea contra el jefe. Conservas tu progreso", GLUT_BITMAP_HELVETICA_18, 1, 0.85f, 0.8f);
        else
            textoCentrado(winH / 2 - 15, "Perdiste todo el progreso: vuelves al lobby desde cero", GLUT_BITMAP_HELVETICA_18, 1, 0.85f, 0.8f);
        capa(0, 0, 0, k > 0.75f ? (k - 0.75f) * 4.0f : 0);
    }
    if (e->tiempoVictoria > 0)
        dibujarVictoria(e->tiempoVictoria);
    capa(0, 0, 0, e->fundido);
    terminar2D();
}

static void dibujarRalentizar(float restante)
{
    int i;
    float k = restante > 3.6f ? (4.0f - restante) * 2.5f : (restante < 0.4f ? restante * 2.5f : 1.0f);
    capa(0.1f, 0.9f, 0.6f, 0.10f * k);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    for (i = 0; i < 6; i++)
    {
        float y = fmodf(tiempoJuego * 40.0f + i * winH / 6.0f, (float)winH);
        rectangulo(0, y, (float)winW, y + 2, 0.2f, 1.0f, 0.8f, 0.10f * k);
    }
    rectangulo(0, 0, 14, (float)winH, 1.0f, 0.2f, 0.6f, 0.25f * k);
    rectangulo((float)winW - 14, 0, (float)winW, (float)winH, 0.2f, 1.0f, 0.9f, 0.25f * k);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

static void dibujarBarraJefe(const EstadoHUD *e)
{
    char buf[96];
    float ancho = winW * 0.5f, x0 = (winW - ancho) / 2, y0 = winH - 110.0f, f = jefeVidaFraccion();
    if (jefePresente())
    {
        rectangulo(x0 - 3, y0 - 3, x0 + ancho + 3, y0 + 17, 0, 0, 0, 0.7f);
        if (jefeEscudo())
            rectangulo(x0, y0, x0 + ancho * f, y0 + 14, 0.45f, 0.4f, 1.0f, 0.95f);
        else
            rectangulo(x0, y0, x0 + ancho * f, y0 + 14, 0.85f, 0.1f + 0.1f * sinf(tiempoJuego * 6), 0.08f, 0.95f);
        rectangulo(x0 + ancho * 0.25f - 1, y0, x0 + ancho * 0.25f + 1, y0 + 14, 1, 1, 1, 0.5f);
        rectangulo(x0 + ancho * 0.50f - 1, y0, x0 + ancho * 0.50f + 1, y0 + 14, 1, 1, 1, 0.5f);
        rectangulo(x0 + ancho * 0.75f - 1, y0, x0 + ancho * 0.75f + 1, y0 + 14, 1, 1, 1, 0.5f);
        textoCentrado((int)y0 + 24, nombreFaseJefe(), GLUT_BITMAP_HELVETICA_18, 1, 0.45f, 0.35f);
        snprintf(buf, sizeof buf, "Expresión: %s", nombreExpresionJefe());
        textoCentrado((int)y0 - 18, buf, GLUT_BITMAP_HELVETICA_12, 0.85f, 0.85f, 0.85f);
    }
    if (e->ralentizarRestante > 0)
        snprintf(buf, sizeof buf, "[C] RALENTIZAR ACTIVO %.1f s", e->ralentizarRestante);
    else if (e->ralentizarEspera > 0)
        snprintf(buf, sizeof buf, "[C] RALENTIZAR en %d s", (int)ceilf(e->ralentizarEspera));
    else
        snprintf(buf, sizeof buf, "[C] RALENTIZAR LISTO");
    textoColor(winW / 2 - 90, 55, buf, GLUT_BITMAP_HELVETICA_12, 0.3f, 1.0f, 0.8f);
    if (jefeOscuridad() && !linternaEncendida())
        textoCentrado(winH - 135, "Luz apagada: no te ven, pero disparar te delata. [F] encender", GLUT_BITMAP_HELVETICA_12, 0.6f, 0.7f, 0.9f);
}

static void dibujarVictoria(float t)
{
    float k = t > 1.5f ? 1.0f : t / 1.5f;
    capa(0, 0, 0, 0.75f * k);
    textoCentrado(winH / 2 + 60, "¡VICTORIA!", GLUT_BITMAP_TIMES_ROMAN_24, 1, 0.85f, 0.3f);
    textoCentrado(winH / 2 + 20, "Derrotaste a la cabeza y salvaste la estación ARES-7", GLUT_BITMAP_HELVETICA_18, 1, 1, 1);
    if (t > 2.0f)
    {
        textoCentrado(winH / 2 - 30, "¿Quieres volver a jugar?", GLUT_BITMAP_HELVETICA_18, 1, 1, 0.7f);
        textoCentrado(winH / 2 - 65, "[S] Sí, reiniciar el juego          [N] No, salir", GLUT_BITMAP_HELVETICA_18, 0.7f, 0.9f, 0.7f);
    }
}
