#include "arma.h"
#include "sprite.h"
#include "iluminacion.h"
#include "tienda.h"

typedef enum
{
    W_READY,
    W_FIRE1,
    W_FIRE2,
    W_FIRE3,
    W_FIRE4,
    W_FIRE5
} WState;

int balas = CARGADOR;
int balasMetralleta = CARGADOR_METRALLETA;
TipoArma armaActual = ARMA_PISTOLA;
static TipoArma armaDeseada = ARMA_PISTOLA;
static WState wState = W_READY;
static float wTics = 0;
static float flashTics = 0;
static float bajarCambio = 0.0f;
static int recargando = 0;
static float tRecarga = 0.0f;
static TipoArma armaGuardada = ARMA_PISTOLA;
static int encendida = 1;
static int luzTactica;
static float calor;
static float sobrecalentada;
static int soltar = 0;
static Sprite sPisA, sPisB, sPisC, sFlash;
static Sprite sPung[4];
static Sprite sChg[2], sChgF[2];
static int cuadroFogonazo = 0;
static const int durPistola[] = {0, 4, 6, 4, 5};
static const int durMano[] = {0, 4, 4, 5, 4, 5};
static const int durMetralleta[] = {0, 4, 4};

float calorMetralleta(void);
float enfriamientoMetralleta(void);
void cargarArma(void);
static int ultimoPaso(void);
static int duracion(WState s);
static int *municion(void);
static int capacidad(void);
static int usaBalas(void);
static void accionArma(void);
static void setWeapon(WState s);
void cambiarArma(TipoArma arma);
void alternarArma(void);
void forzarLinterna(int activar);
void reiniciarArmas(void);
void alternarLinterna(void);
int linternaEncendida(void);
void activarLuzTactica(int activar);
int luzTacticaActiva(void);
int armaFogonazo(void);
void iniciarRecarga(void);
void tickWeapon(float tics, int fireHeld);
void tickRecarga(float dt);
static void offsetRecarga(float *bajar, float *girar);
static void color3(int r, int g, int b);
static void rect(float x0, float y0, float x1, float y1);
static void quad(float a, float b, float c, float d, float e, float f, float g, float h);
static void ellipse(float cx, float cy, float rx, float ry);
static void resplandor(float cx, float cy, float rx, float ry, float alfa);
static void drawShapeHand(float ox, float oy, int flash);
void dibujarArma(float balanceo, float cant_balanceo);

float calorMetralleta(void)
{
    return calor;
}

float enfriamientoMetralleta(void)
{
    return sobrecalentada;
}

void cargarArma(void)
{
    sPisA = loadSprite("pisga0", -134, -100);
    sPisB = loadSprite("pisgb0", -133, -92);
    sPisC = loadSprite("pisgc0", -133, -92);
    sFlash = loadSprite("pisfa0", -144, -79);
    sPung[0] = loadSprite("punga0", -64, -112);
    sPung[1] = loadSprite("pungb0", -77, -102);
    sPung[2] = loadSprite("pungc0", -69, -84);
    sPung[3] = loadSprite("pungd0", -63, -71);
    sChg[0] = loadSprite("chgga0", -107, -117);
    sChg[1] = loadSprite("chggb0", -107, -121);
    sChgF[0] = loadSprite("chgfa0", -126, -98);
    sChgF[1] = loadSprite("chgfb0", -128, -111);
}

static int ultimoPaso(void)
{
    if (armaActual == ARMA_METRALLETA)
        return W_FIRE2;
    return armaActual == ARMA_PISTOLA ? W_FIRE4 : W_FIRE5;
}

static int duracion(WState s)
{
    if (armaActual == ARMA_METRALLETA)
        return durMetralleta[s];
    return armaActual == ARMA_PISTOLA ? durPistola[s] : durMano[s];
}

static int *municion(void)
{
    return armaActual == ARMA_METRALLETA ? &balasMetralleta : &balas;
}

static int capacidad(void)
{
    return armaActual == ARMA_METRALLETA ? CARGADOR_METRALLETA : CARGADOR;
}

static int usaBalas(void)
{
    return armaActual == ARMA_PISTOLA || armaActual == ARMA_METRALLETA;
}

static void accionArma(void)
{
    if (armaActual == ARMA_METRALLETA)
    {
        if (balasMetralleta <= 0 || sobrecalentada > 0)
            return;
        flashTics = 4;
        balasMetralleta--;
        ataqueJugador(64.0f, 5 * (rand() % 3 + 1), 0);
        calor += CALOR_POR_DISPARO;
        if (calor >= 1.0f)
        {
            calor = 1.0f;
            sobrecalentada = ENFRIAMIENTO_METRALLETA;
            mostrarMensaje("¡La metralleta se sobrecalentó! Espera 7 segundos");
        }
    }
    else if (armaActual == ARMA_PISTOLA)
    {
        flashTics = 7;
        balas--;
        ataqueJugador(64.0f, 5 * (rand() % 3 + 1), 0);
    }
    else
    {
        usarMano();
    }
}

static void setWeapon(WState s)
{
    wState = s;
    wTics = (float)duracion(s);
    if (armaActual == ARMA_METRALLETA && (s == W_FIRE1 || s == W_FIRE2))
    {
        cuadroFogonazo = s == W_FIRE1 ? 0 : 1;
        accionArma();
    }
    else if (s == W_FIRE2)
        accionArma();
}

void cambiarArma(TipoArma arma)
{
    if (armaActual == ARMA_LINTERNA)
        return;
    if (arma == ARMA_METRALLETA && !tieneObjeto(OBJ_METRALLETA))
    {
        mostrarMensaje("No tienes la metralleta. Se vende en la tienda del lobby");
        return;
    }
    armaDeseada = arma;
}

void alternarArma(void)
{
    if (armaActual == ARMA_LINTERNA)
        return;
    if (armaDeseada == ARMA_PISTOLA)
        armaDeseada = ARMA_MANO;
    else if (armaDeseada == ARMA_MANO && tieneObjeto(OBJ_METRALLETA))
        armaDeseada = ARMA_METRALLETA;
    else
        armaDeseada = ARMA_PISTOLA;
}

void forzarLinterna(int activar)
{
    if (activar && armaActual != ARMA_LINTERNA)
    {
        armaGuardada = armaActual;
        armaActual = armaDeseada = ARMA_LINTERNA;
        encendida = 1;
    }
    else if (!activar && armaActual == ARMA_LINTERNA)
        armaActual = armaDeseada = armaGuardada;
    wState = W_READY;
    recargando = 0;
    flashTics = 0;
    bajarCambio = 96.0f;
}

void reiniciarArmas(void)
{
    armaActual = armaDeseada = armaGuardada = ARMA_PISTOLA;
    balas = CARGADOR;
    balasMetralleta = CARGADOR_METRALLETA;
    wState = W_READY;
    recargando = 0;
    flashTics = 0;
    bajarCambio = 96.0f;
    encendida = 1;
    luzTactica = 0;
    calor = 0;
    sobrecalentada = 0;
}

void alternarLinterna(void)
{
    if (armaActual == ARMA_LINTERNA || luzTactica)
        encendida = !encendida;
}

int linternaEncendida(void)
{
    if (!encendida)
        return 0;
    return armaActual == ARMA_LINTERNA || (luzTactica && armaActual != ARMA_MANO);
}

void activarLuzTactica(int activar)
{
    if (activar && !luzTactica)
        encendida = 1;
    luzTactica = activar;
}

int luzTacticaActiva(void)
{
    return luzTactica;
}

int armaFogonazo(void)
{
    return flashTics > 0;
}

void iniciarRecarga(void)
{
    if (!usaBalas() || recargando || *municion() == capacidad() || wState != W_READY || bajarCambio > 0)
        return;
    recargando = 1;
    tRecarga = 0.0f;
}

void tickWeapon(float tics, int fireHeld)
{
    if (flashTics > 0)
        flashTics -= tics;

    if (wState == W_READY && !recargando && armaDeseada != armaActual)
    {
        bajarCambio += tics * 12.0f;
        if (bajarCambio >= 96.0f)
        {
            bajarCambio = 96.0f;
            armaActual = armaDeseada;
        }
        return;
    }
    if (wState == W_READY && bajarCambio > 0)
    {
        bajarCambio -= tics * 12.0f;
        if (bajarCambio < 0)
            bajarCambio = 0;
        return;
    }

    if (armaActual == ARMA_LINTERNA)
        return;
    if (!fireHeld)
        soltar = 0;
    if (wState == W_READY)
    {
        if (fireHeld && armaActual == ARMA_METRALLETA && sobrecalentada > 0)
        {
            if (!soltar)
            {
                char buf[64];
                snprintf(buf, sizeof buf, "La metralleta se está enfriando: %d s", (int)ceilf(sobrecalentada));
                mostrarMensaje(buf);
            }
            soltar = 1;
            return;
        }
        if (fireHeld && !recargando && !(armaActual == ARMA_MANO && soltar))
        {
            if (armaActual == ARMA_MANO)
                soltar = 1;
            if (armaActual == ARMA_MANO || *municion() > 0)
                setWeapon(W_FIRE1);
            else
                iniciarRecarga();
        }
        return;
    }
    wTics -= tics;
    if (wTics <= 0)
    {
        if ((int)wState == ultimoPaso())
        {
            if (fireHeld && usaBalas() && *municion() > 0 && armaDeseada == armaActual && !(armaActual == ARMA_METRALLETA && sobrecalentada > 0))
                setWeapon(W_FIRE1);
            else
                wState = W_READY;
        }
        else
            setWeapon((WState)(wState + 1));
    }
}

void tickRecarga(float dt)
{
    if (sobrecalentada > 0)
    {
        sobrecalentada -= dt;
        if (sobrecalentada <= 0)
        {
            sobrecalentada = 0;
            calor = 0;
            mostrarMensaje("La metralleta se enfrió");
        }
    }
    else if (calor > 0 && (wState == W_READY || armaActual != ARMA_METRALLETA))
    {
        calor -= ENFRIADO_POR_SEGUNDO * dt;
        if (calor < 0)
            calor = 0;
    }
    if (!recargando)
        return;
    tRecarga += dt;
    if (*municion() < capacidad() && tRecarga >= T_BAJAR + T_CAMBIO * 0.5f)
        *municion() = capacidad();
    if (tRecarga >= T_BAJAR + T_CAMBIO + T_SUBIR)
        recargando = 0;
}

static void offsetRecarga(float *bajar, float *girar)
{
    float t = tRecarga, k;
    *bajar = 0.0f;
    *girar = 0.0f;
    if (!recargando)
        return;
    if (t < T_BAJAR)
        k = t / T_BAJAR;
    else if (t < T_BAJAR + T_CAMBIO)
        k = 1.0f;
    else
        k = 1.0f - (t - T_BAJAR - T_CAMBIO) / T_SUBIR;
    if (k < 0)
        k = 0;
    k = k * k * (3 - 2 * k);
    *bajar = 70.0f * k;
    *girar = 25.0f * k;
    if (t > T_BAJAR + T_CAMBIO * 0.5f && t < T_BAJAR + T_CAMBIO * 0.5f + 0.08f)
        *bajar += 6.0f;
}

static void color3(int r, int g, int b)
{
    glColor3ub(r, g, b);
}

static void rect(float x0, float y0, float x1, float y1)
{
    glBegin(GL_QUADS);
    glVertex2f(x0, y0);
    glVertex2f(x1, y0);
    glVertex2f(x1, y1);
    glVertex2f(x0, y1);
    glEnd();
}

static void quad(float a, float b, float c, float d, float e, float f, float g, float h)
{
    glBegin(GL_QUADS);
    glVertex2f(a, b);
    glVertex2f(c, d);
    glVertex2f(e, f);
    glVertex2f(g, h);
    glEnd();
}

static void ellipse(float cx, float cy, float rx, float ry)
{
    int i;
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (i = 0; i <= 20; i++)
    {
        float a = i / 20.0f * 2 * PI;
        glVertex2f(cx + cosf(a) * rx, cy + sinf(a) * ry);
    }
    glEnd();
}

static void resplandor(float cx, float cy, float rx, float ry, float alfa)
{
    int i;
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(1.0f, 0.95f, 0.75f, alfa);
    glVertex2f(cx, cy);
    glColor4f(1.0f, 0.9f, 0.6f, 0.0f);
    for (i = 0; i <= 24; i++)
    {
        float a = i / 24.0f * 2 * PI;
        glVertex2f(cx + cosf(a) * rx, cy + sinf(a) * ry);
    }
    glEnd();
}

static void drawShapeHand(float ox, float oy, int flash)
{
    glPushMatrix();
    glTranslatef(ox, oy, 0);
    color3(40, 70, 30);
    quad(128, 200, 192, 200, 186, 178, 134, 178);
    color3(170, 110, 75);
    quad(140, 180, 180, 180, 177, 160, 143, 160);
    color3(70, 70, 78);
    quad(147, 150, 173, 150, 168, 102, 152, 102);
    color3(45, 45, 52);
    quad(147, 150, 152, 150, 155, 102, 152, 102);
    color3(105, 105, 115);
    quad(168, 150, 173, 150, 168, 102, 165, 102);
    color3(0, 0, 0);
    rect(157, 101, 163, 105);
    color3(190, 125, 85);
    ellipse(160, 160, 22, 12);
    color3(205, 140, 98);
    ellipse(147, 153, 5, 4);
    ellipse(156, 151, 5, 4);
    ellipse(165, 151, 5, 4);
    ellipse(174, 153, 5, 4);
    color3(185, 120, 80);
    quad(138, 162, 146, 156, 152, 140, 147, 140);
    if (flash)
    {
        color3(255, 200, 60);
        ellipse(160, 92, 14, 11);
        color3(255, 255, 220);
        ellipse(160, 92, 6, 5);
    }
    glPopMatrix();
}

void dibujarArma(float balanceo, float cant_balanceo)
{
    static const int cuadroMano[] = {0, 1, 2, 3, 2, 1};
    float bob = 8.0f * cant_balanceo;
    float sx = 1.0f + cosf(balanceo) * bob;
    float sy = 32.0f + fabsf(sinf(balanceo)) * bob;
    float bajar, girar, luz[3];
    const Sprite *frame;
    int listo;

    offsetRecarga(&bajar, &girar);
    sy += bajar + bajarCambio;

    if (armaActual == ARMA_LINTERNA)
    {
        frame = &sPisA;
        listo = sPisA.ok;
    }
    else if (armaActual == ARMA_METRALLETA)
    {
        frame = &sChg[wState == W_FIRE2 ? 1 : 0];
        listo = sChg[0].ok && sChg[1].ok;
    }
    else if (armaActual == ARMA_PISTOLA)
    {
        if (wState == W_READY)
            frame = &sPisA;
        else if (wState == W_FIRE2)
            frame = &sPisC;
        else
            frame = &sPisB;
        listo = sPisA.ok && sPisB.ok && sPisC.ok;
    }
    else
    {
        frame = &sPung[cuadroMano[wState]];
        listo = sPung[0].ok && sPung[1].ok && sPung[2].ok && sPung[3].ok;
    }

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, 320, 200, 0);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);

    glTranslatef(200.0f, 200.0f, 0.0f);
    glRotatef(girar, 0, 0, 1);
    glTranslatef(-200.0f, -200.0f, 0.0f);

    if (listo)
    {
        glEnable(GL_TEXTURE_2D);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        luzEn(px, ALTURA_OJO, pz, 0, 0, 0, 0, 0, luz);
        if (armaActual == ARMA_LINTERNA)
        {
            float k = encendida ? 0.75f : 0.3f;
            luz[0] = luz[1] = luz[2] = k;
        }
        else
        {
            luz[0] += 0.3f;
            luz[1] += 0.3f;
            luz[2] += 0.3f;
        }
        if (armaActual == ARMA_METRALLETA && calor > 0)
        {
            float rojo = sobrecalentada > 0 ? 0.5f + 0.3f * sinf(tiempoJuego * 8.0f) : 0.0f;
            luz[0] += calor * 0.4f + rojo;
            luz[1] *= 1.0f - 0.55f * calor;
            luz[2] *= 1.0f - 0.7f * calor;
        }
        colorIluminado(1, 1, 1, luz);
        if (jugadorInvisible())
            glColor4f(0.25f, 0.28f, 0.38f, 0.45f);
        drawPSprite(frame, sx, sy);
        glColor3f(1, 1, 1);
        if (armaActual == ARMA_METRALLETA && flashTics > 0 && sChgF[cuadroFogonazo].ok)
            drawPSprite(&sChgF[cuadroFogonazo], sx, sy);
        if (linternaEncendida() && armaActual != ARMA_METRALLETA && !(armaActual == ARMA_PISTOLA && flashTics > 0))
        {
            glDisable(GL_TEXTURE_2D);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            resplandor(sx + 159.0f, sy + 104.0f, 34, 22, 0.45f);
            resplandor(sx + 159.0f, sy + 104.0f, 10, 7, 0.8f);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        }
        if (armaActual == ARMA_PISTOLA && flashTics > 0 && sFlash.ok)
            drawPSprite(&sFlash, sx, sy);
        glDisable(GL_BLEND);
        glDisable(GL_TEXTURE_2D);
    }
    else if (armaActual == ARMA_PISTOLA || armaActual == ARMA_LINTERNA)
    {
        drawShapeHand(sx - 1, sy - 28 - (wState == W_FIRE2 ? 6 : 0), flashTics > 0);
    }

    glEnable(GL_DEPTH_TEST);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}
