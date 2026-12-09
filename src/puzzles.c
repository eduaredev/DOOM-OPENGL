#include "puzzles.h"
#include "sprite.h"
#include "niveles.h"
#include "escenario.h"
#include "iluminacion.h"
#include "enemigos.h"
#include "tienda.h"

#define MAX_PIEZAS 16
#define MAX_LLAVES 8
#define MAX_TRAMPAS 32
#define ALCANCE_MANO 2.3f
#define PERIODO_TRAMPA 2.4f
#define TIEMPO_TRAMPA_ACTIVA 1.1f

typedef enum
{
    PZ_PLACA,
    PZ_ALTAR,
    PZ_PANTALLA,
    PZ_INTERRUPTOR,
    PZ_TIENDA
} TipoPieza;

typedef struct
{
    TipoPieza tipo;
    float x, z, brillo;
    int indice, valor;
} Pieza;

typedef struct
{
    float x, z, fase;
    int color, activa;
} Llave;

typedef struct
{
    int cx, cz;
    float fase;
} Trampa;

enum
{
    OBJ_NADA,
    OBJ_PIEZA,
    OBJ_LLAVE
};

static Pieza piezas[MAX_PIEZAS];
static int nPiezas, nPlacas, nAltares, nPantallas, nInterruptores;
static Llave llaves[MAX_LLAVES];
static int nLlaves;
static Trampa trampas[MAX_TRAMPAS];
static int nTrampas;
static int enMano = -1;
static int codigo[3];
static const int solucionAltares[3] = {LLAVE_AZUL, LLAVE_ROJA, LLAVE_AMARILLA};
static const char *leido;
static float leidoX, leidoZ;
static float esperaTrampa;
static int tipoObjetivo, indiceObjetivo;
static Sprite sLlave[3][2];
static const float coloresLlave[3][3] = {
    {1.0f, 0.22f, 0.15f},
    {0.3f, 0.5f, 1.0f},
    {1.0f, 0.88f, 0.2f}};

void cargarPuzzles(void);
void reiniciarPuzzles(void);
static Pieza *nuevaPieza(TipoPieza tipo, float x, float z);
void agregarPlaca(float x, float z);
void agregarAltar(float x, float z);
void agregarPantalla(float x, float z);
void agregarInterruptor(float x, float z);
void agregarMostrador(float x, float z);
int totalInterruptores(void);
int interruptoresActivos(void);
void agregarLlave(int color, float x, float z);
void agregarTrampa(int cx, int cz, int ola);
void fijarCodigo(int a, int b, int c);
const char *nombreLlave(int color);
void colorLlave(int color, float out[3]);
int llaveEnMano(void);
const char *textoLeido(void);
static int trampaActiva(const Trampa *t);
void actualizarPuzzles(float dt);
static float rayoCirculo(float ox, float oz, float dx, float dz, float cx, float cz, float r);
static void buscarObjetivo(void);
const char *textoObjetivoMano(void);
static void revisarAltares(void);
static void revisarCodigo(void);
int interactuarMano(void);
void empujarJugadorPuzzles(void);
static void caja(float x, float z, float mitad, float alto, float r, float g, float b);
static void placaSuperior(float x, float z, float mitad, float y, float r, float g, float b);
static void dibujarPicos(float x0, float z0, float altura, int activa);
static void dibujarTrampa(const Trampa *t);
void dibujarPuzzles(void);
void dibujarSpritesPuzzles(void);
void lucesPuzzles(void);
void dibujarPuzzlesMapa(float ox, float oy, float escala, int alto);
void dibujarLlaveCargada(float balanceo, float cant_balanceo);

void cargarPuzzles(void)
{
    int f;
    char nombre[16];
    for (f = 0; f < 2; f++)
    {
        snprintf(nombre, sizeof nombre, "rkey%c0", 'a' + f);
        sLlave[LLAVE_ROJA][f] = loadSpriteMundo(nombre);
        snprintf(nombre, sizeof nombre, "bkey%c0", 'a' + f);
        sLlave[LLAVE_AZUL][f] = loadSpriteMundo(nombre);
        snprintf(nombre, sizeof nombre, "ykey%c0", 'a' + f);
        sLlave[LLAVE_AMARILLA][f] = loadSpriteMundo(nombre);
    }
}

void reiniciarPuzzles(void)
{
    nPiezas = nPlacas = nAltares = nPantallas = nInterruptores = nLlaves = nTrampas = 0;
    enMano = -1;
    leido = NULL;
    esperaTrampa = 0;
}

static Pieza *nuevaPieza(TipoPieza tipo, float x, float z)
{
    Pieza *p;
    if (nPiezas >= MAX_PIEZAS)
        return NULL;
    p = &piezas[nPiezas++];
    p->tipo = tipo;
    p->x = x;
    p->z = z;
    p->brillo = 0;
    p->valor = tipo == PZ_ALTAR ? -1 : 0;
    p->indice = 0;
    return p;
}

void agregarPlaca(float x, float z)
{
    Pieza *p = nuevaPieza(PZ_PLACA, x, z);
    if (p)
        p->indice = nPlacas++;
}

void agregarAltar(float x, float z)
{
    Pieza *p = nuevaPieza(PZ_ALTAR, x, z);
    if (p)
        p->indice = nAltares++;
}

void agregarPantalla(float x, float z)
{
    Pieza *p = nuevaPieza(PZ_PANTALLA, x, z);
    if (p)
        p->indice = nPantallas++;
}

void agregarInterruptor(float x, float z)
{
    Pieza *p = nuevaPieza(PZ_INTERRUPTOR, x, z);
    if (p)
        p->indice = nInterruptores++;
}

void agregarMostrador(float x, float z)
{
    nuevaPieza(PZ_TIENDA, x, z);
}

int totalInterruptores(void)
{
    return nInterruptores;
}

int interruptoresActivos(void)
{
    int i, n = 0;
    for (i = 0; i < nPiezas; i++)
        if (piezas[i].tipo == PZ_INTERRUPTOR && piezas[i].valor)
            n++;
    return n;
}

void agregarLlave(int color, float x, float z)
{
    Llave *l;
    if (nLlaves >= MAX_LLAVES)
        return;
    l = &llaves[nLlaves++];
    l->color = color;
    l->x = x;
    l->z = z;
    l->fase = aleatorio() * 6.28f;
    l->activa = 1;
}

void agregarTrampa(int cx, int cz, int ola)
{
    Trampa *t;
    if (nTrampas >= MAX_TRAMPAS)
        return;
    t = &trampas[nTrampas++];
    t->cx = cx;
    t->cz = cz;
    if (ola)
        t->fase = PERIODO_TRAMPA - cx * 0.4f;
    else
        t->fase = (float)((cx * 3 + cz * 5) % 4) * 0.6f;
}

void fijarCodigo(int a, int b, int c)
{
    codigo[0] = a;
    codigo[1] = b;
    codigo[2] = c;
}

const char *nombreLlave(int color)
{
    static const char *nombres[3] = {"roja", "azul", "amarilla"};
    return nombres[color];
}

void colorLlave(int color, float out[3])
{
    out[0] = coloresLlave[color][0];
    out[1] = coloresLlave[color][1];
    out[2] = coloresLlave[color][2];
}

int llaveEnMano(void)
{
    return enMano;
}

const char *textoLeido(void)
{
    return leido;
}

static int trampaActiva(const Trampa *t)
{
    return fmodf(tiempoJuego + t->fase, PERIODO_TRAMPA) < TIEMPO_TRAMPA_ACTIVA;
}

void actualizarPuzzles(float dt)
{
    int i, cx = celdaDe(px), cz = celdaDe(pz);
    for (i = 0; i < nPiezas; i++)
        if (piezas[i].brillo > 0)
            piezas[i].brillo -= dt;
    if (leido && hypotf(px - leidoX, pz - leidoZ) > 2.5f)
        leido = NULL;
    if (esperaTrampa > 0)
        esperaTrampa -= dt;
    for (i = 0; i < nTrampas; i++)
        if (trampas[i].cx == cx && trampas[i].cz == cz && trampaActiva(&trampas[i]) && esperaTrampa <= 0)
        {
            danarJugador(6);
            esperaTrampa = 0.5f;
        }
}

static float rayoCirculo(float ox, float oz, float dx, float dz, float cx, float cz, float r)
{
    float vx = cx - ox, vz = cz - oz, t = vx * dx + vz * dz, p2;
    if (t <= 0)
        return -1;
    p2 = vx * vx + vz * vz - t * t;
    return p2 < r * r ? t : -1;
}

static void buscarObjetivo(void)
{
    float dx = sinf(pAngle), dz = -cosf(pAngle), mejor, t;
    int i;
    tipoObjetivo = OBJ_NADA;
    mejor = rayoPared(px, pz, dx, dz, ALCANCE_MANO, NULL, NULL);
    for (i = 0; i < nPiezas; i++)
    {
        t = rayoCirculo(px, pz, dx, dz, piezas[i].x, piezas[i].z, piezas[i].tipo == PZ_TIENDA ? 0.9f : 0.6f);
        if (t > 0 && t < mejor)
        {
            mejor = t;
            tipoObjetivo = OBJ_PIEZA;
            indiceObjetivo = i;
        }
    }
    for (i = 0; i < nLlaves; i++)
    {
        if (!llaves[i].activa)
            continue;
        t = rayoCirculo(px, pz, dx, dz, llaves[i].x, llaves[i].z, 0.5f);
        if (t > 0 && t < mejor)
        {
            mejor = t;
            tipoObjetivo = OBJ_LLAVE;
            indiceObjetivo = i;
        }
    }
}

const char *textoObjetivoMano(void)
{
    static char buf[96];
    buscarObjetivo();
    if (tipoObjetivo == OBJ_LLAVE)
    {
        snprintf(buf, sizeof buf, enMano >= 0 ? "Cambiar por la llave %s" : "Agarrar la llave %s", nombreLlave(llaves[indiceObjetivo].color));
        return buf;
    }
    if (tipoObjetivo == OBJ_PIEZA)
    {
        Pieza *p = &piezas[indiceObjetivo];
        switch (p->tipo)
        {
        case PZ_PLACA:
            return "Leer la placa";
        case PZ_INTERRUPTOR:
            if (nivel->tipo == SALA_LLAVES)
                return p->valor ? "La palanca ya está abajo" : "Jalar la palanca";
            return p->valor ? "Este interruptor ya está activado" : "Activar el interruptor";
        case PZ_TIENDA:
            return "Abrir la tienda";
        case PZ_PANTALLA:
            return salaTerminada ? "La cerradura ya está abierta" : "Cambiar el número";
        case PZ_ALTAR:
            if (salaTerminada)
                return "Los altares ya están resueltos";
            if (enMano >= 0 && p->valor < 0)
            {
                snprintf(buf, sizeof buf, "Colocar la llave %s", nombreLlave(enMano));
                return buf;
            }
            if (p->valor >= 0 && enMano < 0)
            {
                snprintf(buf, sizeof buf, "Tomar la llave %s", nombreLlave(p->valor));
                return buf;
            }
            if (p->valor >= 0)
            {
                snprintf(buf, sizeof buf, "Cambiar por la llave %s", nombreLlave(p->valor));
                return buf;
            }
            return "Altar vacío (trae una llave)";
        }
    }
    return NULL;
}

static void revisarAltares(void)
{
    int i, llenos = 0, bien = 0;
    for (i = 0; i < nPiezas; i++)
        if (piezas[i].tipo == PZ_ALTAR && piezas[i].valor >= 0)
        {
            llenos++;
            if (piezas[i].indice < 3 && piezas[i].valor == solucionAltares[piezas[i].indice])
                bien++;
        }
    if (bien == 3)
        completarSala("Los altares brillan... SALA COMPLETADA. La salida se abrió");
    else if (llenos == 3)
        castigoAltares();
}

static void revisarCodigo(void)
{
    int i, bien = 0;
    for (i = 0; i < nPiezas; i++)
        if (piezas[i].tipo == PZ_PANTALLA && piezas[i].indice < 3 && piezas[i].valor == codigo[piezas[i].indice])
            bien++;
    if (bien == 3)
        completarSala("CLIC. Código correcto. SALA COMPLETADA");
}

int interactuarMano(void)
{
    char buf[128];
    if (!textoObjetivoMano())
        return 0;
    if (tipoObjetivo == OBJ_LLAVE)
    {
        Llave *l = &llaves[indiceObjetivo];
        int anterior = enMano;
        enMano = l->color;
        l->activa = 0;
        if (anterior >= 0)
            agregarLlave(anterior, l->x, l->z);
        snprintf(buf, sizeof buf, "Tienes la llave %s", nombreLlave(enMano));
        mostrarMensaje(buf);
        return 1;
    }
    if (tipoObjetivo == OBJ_PIEZA)
    {
        Pieza *p = &piezas[indiceObjetivo];
        switch (p->tipo)
        {
        case PZ_PLACA:
            leido = nivel->placas[p->indice < 6 ? p->indice : 0];
            leidoX = px;
            leidoZ = pz;
            break;
        case PZ_TIENDA:
            abrirTienda();
            break;
        case PZ_INTERRUPTOR:
            if (p->valor)
                break;
            p->valor = 1;
            p->brillo = 0.4f;
            if (nivel->tipo == SALA_LLAVES)
            {
                abrirRejas();
                mostrarMensaje("Se escucha un chirrido metálico... las rejas se abrieron");
                break;
            }
            acelerarAcechador();
            if (interruptoresActivos() >= nInterruptores)
                completarSala("Los 3 interruptores están activos. La salida se abrió. CORRE");
            else
            {
                snprintf(buf, sizeof buf, "Interruptor %d de %d activado. El acechador se enfurece...", interruptoresActivos(), nInterruptores);
                mostrarMensaje(buf);
            }
            break;
        case PZ_PANTALLA:
            if (salaTerminada)
                break;
            p->valor = (p->valor + 1) % 10;
            p->brillo = 0.15f;
            revisarCodigo();
            break;
        case PZ_ALTAR:
            if (salaTerminada)
                break;
            if (enMano >= 0 && p->valor < 0)
            {
                p->valor = enMano;
                enMano = -1;
                revisarAltares();
            }
            else if (enMano < 0 && p->valor >= 0)
            {
                enMano = p->valor;
                p->valor = -1;
            }
            else if (enMano >= 0 && p->valor >= 0)
            {
                int otra = p->valor;
                p->valor = enMano;
                enMano = otra;
                revisarAltares();
            }
            break;
        }
        return 1;
    }
    return 0;
}

void empujarJugadorPuzzles(void)
{
    int i;
    for (i = 0; i < nPiezas; i++)
    {
        float r = piezas[i].tipo == PZ_TIENDA ? 0.85f : 0.55f;
        float dx = px - piezas[i].x, dz = pz - piezas[i].z, d = sqrtf(dx * dx + dz * dz), m = RADIO_JUGADOR + r;
        if (d < m && d > 1e-4f)
        {
            px = piezas[i].x + dx / d * m;
            pz = piezas[i].z + dz / d * m;
        }
    }
}

static void caja(float x, float z, float mitad, float alto, float r, float g, float b)
{
    static const float N[5][3] = {{0, 0, 1}, {0, 0, -1}, {1, 0, 0}, {-1, 0, 0}, {0, 1, 0}};
    float V[5][4][3] = {
        {{x - mitad, 0, z + mitad}, {x + mitad, 0, z + mitad}, {x + mitad, alto, z + mitad}, {x - mitad, alto, z + mitad}},
        {{x + mitad, 0, z - mitad}, {x - mitad, 0, z - mitad}, {x - mitad, alto, z - mitad}, {x + mitad, alto, z - mitad}},
        {{x + mitad, 0, z + mitad}, {x + mitad, 0, z - mitad}, {x + mitad, alto, z - mitad}, {x + mitad, alto, z + mitad}},
        {{x - mitad, 0, z - mitad}, {x - mitad, 0, z + mitad}, {x - mitad, alto, z + mitad}, {x - mitad, alto, z - mitad}},
        {{x - mitad, alto, z + mitad}, {x + mitad, alto, z + mitad}, {x + mitad, alto, z - mitad}, {x - mitad, alto, z - mitad}}};
    int f, v;
    float luz[3];
    glBegin(GL_QUADS);
    for (f = 0; f < 5; f++)
        for (v = 0; v < 4; v++)
        {
            luzEn(V[f][v][0], V[f][v][1], V[f][v][2], N[f][0], N[f][1], N[f][2], N[f][0] * 0.05f, N[f][2] * 0.05f, luz);
            colorIluminado(r, g, b, luz);
            glVertex3fv(V[f][v]);
        }
    glEnd();
}

static void placaSuperior(float x, float z, float mitad, float y, float r, float g, float b)
{
    glColor3f(r > 1 ? 1 : r, g > 1 ? 1 : g, b > 1 ? 1 : b);
    glBegin(GL_QUADS);
    glVertex3f(x - mitad, y, z + mitad);
    glVertex3f(x + mitad, y, z + mitad);
    glVertex3f(x + mitad, y, z - mitad);
    glVertex3f(x - mitad, y, z - mitad);
    glEnd();
}

static void dibujarPicos(float x0, float z0, float altura, int activa)
{
    int i, j;
    float paso = CELDA / 4, luz[3];
    glBegin(GL_TRIANGLES);
    for (j = 0; j < 4; j++)
        for (i = 0; i < 4; i++)
        {
            float cx = x0 + (i + 0.5f) * paso, cz = z0 + (j + 0.5f) * paso, r = paso * 0.32f;
            luzEn(cx, 0.1f, cz, 0, 1, 0, 0, 0, luz);
            if (activa)
                luz[0] += 0.35f;
            colorIluminado(0.55f, 0.52f, 0.5f, luz);
            glVertex3f(cx - r, 0.01f, cz - r);
            glVertex3f(cx + r, 0.01f, cz - r);
            glVertex3f(cx, altura, cz);
            glVertex3f(cx + r, 0.01f, cz - r);
            glVertex3f(cx + r, 0.01f, cz + r);
            glVertex3f(cx, altura, cz);
            colorIluminado(0.35f, 0.33f, 0.32f, luz);
            glVertex3f(cx + r, 0.01f, cz + r);
            glVertex3f(cx - r, 0.01f, cz + r);
            glVertex3f(cx, altura, cz);
            glVertex3f(cx - r, 0.01f, cz + r);
            glVertex3f(cx - r, 0.01f, cz - r);
            glVertex3f(cx, altura, cz);
        }
    glEnd();
}

static void dibujarTrampa(const Trampa *t)
{
    float x0 = t->cx * CELDA, z0 = t->cz * CELDA;
    float fase = fmodf(tiempoJuego + t->fase, PERIODO_TRAMPA), altura;
    int i, j;
    float paso = CELDA / 4;
    glColor3f(0.05f, 0.03f, 0.03f);
    glBegin(GL_QUADS);
    for (j = 0; j < 4; j++)
        for (i = 0; i < 4; i++)
        {
            float cx = x0 + (i + 0.5f) * paso, cz = z0 + (j + 0.5f) * paso, r = paso * 0.34f;
            glVertex3f(cx - r, 0.005f, cz - r);
            glVertex3f(cx + r, 0.005f, cz - r);
            glVertex3f(cx + r, 0.005f, cz + r);
            glVertex3f(cx - r, 0.005f, cz + r);
        }
    glEnd();
    if (fase < 0.12f)
        altura = fase / 0.12f * 0.55f;
    else if (fase < TIEMPO_TRAMPA_ACTIVA)
        altura = 0.55f;
    else if (fase < TIEMPO_TRAMPA_ACTIVA + 0.2f)
        altura = 0.55f * (1.0f - (fase - TIEMPO_TRAMPA_ACTIVA) / 0.2f);
    else
        altura = 0.0f;
    if (altura > 0.01f)
        dibujarPicos(x0, z0, altura, fase < TIEMPO_TRAMPA_ACTIVA);
}

void dibujarPuzzles(void)
{
    int i;
    for (i = 0; i < nTrampas; i++)
        dibujarTrampa(&trampas[i]);
    for (i = 0; i < nPiezas; i++)
    {
        Pieza *p = &piezas[i];
        switch (p->tipo)
        {
        case PZ_PLACA:
            caja(p->x, p->z, 0.3f, 1.0f, 0.45f, 0.32f, 0.2f);
            placaSuperior(p->x, p->z, 0.24f, 1.01f, 0.95f, 0.88f, 0.65f);
            break;
        case PZ_ALTAR:
            caja(p->x, p->z, 0.42f, 0.8f, 0.5f, 0.5f, 0.52f);
            if (salaTerminada)
                placaSuperior(p->x, p->z, 0.3f, 0.81f, 0.3f, 1.0f, 0.4f);
            else
                placaSuperior(p->x, p->z, 0.3f, 0.81f, 0.25f, 0.25f, 0.28f);
            break;
        case PZ_TIENDA:
            caja(p->x, p->z, 0.62f, 0.85f, 0.45f, 0.33f, 0.18f);
            placaSuperior(p->x, p->z, 0.55f, 0.86f, 0.9f, 0.7f, 0.2f);
            break;
        case PZ_INTERRUPTOR:
            caja(p->x, p->z, 0.22f, 1.5f, 0.3f, 0.31f, 0.34f);
            if (p->valor)
                placaSuperior(p->x, p->z, 0.16f, 1.51f, 0.2f, 1.0f, 0.3f);
            else
                placaSuperior(p->x, p->z, 0.16f, 1.51f, 1.0f, 0.15f, 0.1f);
            break;
        case PZ_PANTALLA:
        {
            float rx = cosf(pAngle), rz = sinf(pAngle);
            caja(p->x, p->z, 0.35f, 0.9f, 0.25f, 0.27f, 0.32f);
            glColor3f(0.05f, 0.05f, 0.08f);
            glBegin(GL_QUADS);
            glVertex3f(p->x - rx * 0.35f, 0.95f, p->z - rz * 0.35f);
            glVertex3f(p->x + rx * 0.35f, 0.95f, p->z + rz * 0.35f);
            glVertex3f(p->x + rx * 0.35f, 1.75f, p->z + rz * 0.35f);
            glVertex3f(p->x - rx * 0.35f, 1.75f, p->z - rz * 0.35f);
            glEnd();
            if (salaTerminada)
                glColor3f(0.3f, 1.0f, 0.4f);
            else if (p->brillo > 0)
                glColor3f(1, 1, 1);
            else
                glColor3f(0.3f, 0.9f, 1.0f);
            dibujarDigito(p->x - sinf(pAngle) * 0.03f, 1.35f, p->z + cosf(pAngle) * 0.03f, rx, rz, 0.6f, p->valor);
            break;
        }
        }
    }
}

void dibujarSpritesPuzzles(void)
{
    int i, cuadro = (int)(tiempoJuego * 3) & 1;
    glColor3f(1, 1, 1);
    for (i = 0; i < nLlaves; i++)
    {
        float flota = 0.1f + 0.08f * sinf(tiempoJuego * 3.0f + llaves[i].fase);
        if (llaves[i].activa)
            drawBillboard(&sLlave[llaves[i].color][cuadro], llaves[i].x, flota, llaves[i].z, 1.1f);
    }
    for (i = 0; i < nPiezas; i++)
        if (piezas[i].tipo == PZ_TIENDA)
            dibujarMostrador3D(piezas[i].x, piezas[i].z);
    glColor3f(1, 1, 1);
    for (i = 0; i < nPiezas; i++)
        if (piezas[i].tipo == PZ_ALTAR && piezas[i].valor >= 0)
            drawBillboard(&sLlave[piezas[i].valor][0], piezas[i].x, 0.85f, piezas[i].z, 0.7f);
}

void lucesPuzzles(void)
{
    int i;
    for (i = 0; i < nLlaves; i++)
        if (llaves[i].activa)
        {
            const float *c = coloresLlave[llaves[i].color];
            agregarLuz(llaves[i].x, 0.6f, llaves[i].z, c[0], c[1], c[2], 4.0f, 1.2f + 0.3f * sinf(tiempoJuego * 3.0f + llaves[i].fase));
        }
    for (i = 0; i < nPiezas; i++)
    {
        Pieza *p = &piezas[i];
        if (p->tipo == PZ_PLACA)
            agregarLuz(p->x, 1.4f, p->z, 1.0f, 0.9f, 0.6f, 3.0f, 0.7f);
        else if (p->tipo == PZ_TIENDA)
            agregarLuz(p->x, 1.6f, p->z, 1.0f, 0.8f, 0.3f, 5.0f, 1.0f + 0.15f * sinf(tiempoJuego * 3.0f));
        else if (p->tipo == PZ_INTERRUPTOR)
        {
            if (p->valor)
                agregarLuz(p->x, 1.8f, p->z, 0.2f, 1.0f, 0.3f, 3.5f, 0.9f);
            else
                agregarLuz(p->x, 1.8f, p->z, 1.0f, 0.15f, 0.1f, 3.0f, 0.55f + 0.2f * sinf(tiempoJuego * 4.0f));
        }
        else if (p->tipo == PZ_PANTALLA)
            agregarLuz(p->x, 1.4f, p->z, 0.3f, 1.0f, salaTerminada ? 0.4f : 0.9f, 3.0f, 0.6f);
        else if (p->valor >= 0)
        {
            const float *c = coloresLlave[p->valor];
            agregarLuz(p->x, 1.2f, p->z, c[0], c[1], c[2], 3.0f, 0.9f);
        }
        if (p->tipo == PZ_ALTAR && salaTerminada)
            agregarLuz(p->x, 1.5f, p->z, 0.3f, 1.0f, 0.4f, 4.0f, 1.0f);
    }
    for (i = 0; i < nTrampas; i++)
        if (trampaActiva(&trampas[i]))
            agregarLuz((trampas[i].cx + 0.5f) * CELDA, 0.3f, (trampas[i].cz + 0.5f) * CELDA, 1.0f, 0.2f, 0.1f, 2.5f, 0.6f);
}

void dibujarPuzzlesMapa(float ox, float oy, float escala, int alto)
{
    int i;
    glPointSize(8);
    glBegin(GL_POINTS);
    for (i = 0; i < nLlaves; i++)
        if (llaves[i].activa)
        {
            glColor3fv(coloresLlave[llaves[i].color]);
            glVertex2f(ox + llaves[i].x / CELDA * escala, alto - (oy + llaves[i].z / CELDA * escala));
        }
    glColor3f(1, 1, 1);
    for (i = 0; i < nPiezas; i++)
        glVertex2f(ox + piezas[i].x / CELDA * escala, alto - (oy + piezas[i].z / CELDA * escala));
    glColor3f(1, 0.2f, 0.1f);
    for (i = 0; i < nTrampas; i++)
        glVertex2f(ox + (trampas[i].cx + 0.5f) * escala, alto - (oy + (trampas[i].cz + 0.5f) * escala));
    glEnd();
    glPointSize(1);
}

void dibujarLlaveCargada(float balanceo, float cant_balanceo)
{
    const Sprite *s;
    float c[3], flota, x, y, esc = 2.4f, w, h, ang;
    int i;
    if (enMano < 0)
        return;
    s = &sLlave[enMano][(int)(tiempoJuego * 3) & 1];
    if (!s->ok)
        return;
    colorLlave(enMano, c);
    flota = sinf(tiempoJuego * 2.2f) * 4.0f + fabsf(sinf(balanceo)) * 6.0f * cant_balanceo;
    x = 92.0f + cosf(balanceo) * 5.0f * cant_balanceo;
    y = 118.0f + flota;
    ang = sinf(tiempoJuego * 1.7f) * 8.0f;
    w = s->w * esc;
    h = s->h * esc;
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, 320, 200, 0);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(c[0], c[1], c[2], 0.35f);
    glVertex2f(x, y);
    glColor4f(c[0], c[1], c[2], 0.0f);
    for (i = 0; i <= 24; i++)
    {
        float a = i / 24.0f * 2 * PI;
        glVertex2f(x + cosf(a) * w * 0.9f, y + sinf(a) * h * 0.75f);
    }
    glEnd();
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_TEXTURE_2D);
    glTranslatef(x, y, 0);
    glRotatef(ang, 0, 0, 1);
    glColor3f(1, 1, 1);
    glBindTexture(GL_TEXTURE_2D, s->tex);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0);
    glVertex2f(-w / 2, -h / 2);
    glTexCoord2f(1, 0);
    glVertex2f(w / 2, -h / 2);
    glTexCoord2f(1, 1);
    glVertex2f(w / 2, h / 2);
    glTexCoord2f(0, 1);
    glVertex2f(-w / 2, h / 2);
    glEnd();
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}
