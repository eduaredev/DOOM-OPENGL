#include "objetos.h"
#include "sprite.h"
#include "enemigos.h"
#include "iluminacion.h"

#define MAX_LAMPARAS 16
#define MAX_BARRILES 16
#define MAX_EFECTOS 64
#define BARREL_R (10.0f * DU)
#define RADIO_LAMPARA (16.0f * DU)
#define RADIO_EXPLOSION (128.0f * DU)
#define MAX_BOTIQUINES 16

typedef struct
{
    TipoLampara tipo;
    float x, z;
} Lampara;

typedef struct
{
    float x, z;
    int estado, cuadro;
    float tics;
} Barril;

typedef struct
{
    TipoEfecto tipo;
    float x, y, z, tics;
    int cuadro;
} Efecto;

typedef struct
{
    TipoBotiquin tipo;
    float x, z, fase;
    int activo;
} Botiquin;

static Botiquin botiquines[MAX_BOTIQUINES];
static int nBotiquines;
static Lampara lamparas[MAX_LAMPARAS];
static int nLamparas;
static Barril barriles[MAX_BARRILES];
static int nBarriles;
static Efecto efectos[MAX_EFECTOS];
static int nEfectos;
static Sprite sLampara[4], sColumna;
static Sprite sBarril[2], sExplosion[5];
static Sprite sHumo[4], sSangre[3];
static Sprite sStim, sMedi;
static const int ticsExplosion[5] = {5, 5, 5, 10, 10};

void cargarObjetos(void);
void reiniciarObjetos(void);
void agregarBotiquin(TipoBotiquin tipo, float x, float z);
void recogerBotiquines(void);
void agregarLampara(TipoLampara tipo, float x, float z);
void agregarBarril(float x, float z);
void crearEfecto(TipoEfecto tipo, float x, float y, float z);
void explotarBarril(int i);
static void danioExplosion(const Barril *origen);
float rayoBarriles(float ox, float oz, float dx, float dz, float maxd, int *golpeado);
void actualizarObjetos(float tics);
static void empujar(float x, float z, float radio);
void empujarJugadorObjetos(void);
void dibujarObjetos(void);
void lucesObjetos(void);

void cargarObjetos(void)
{
    char nombre[16];
    int f;
    for (f = 0; f < 4; f++)
    {
        snprintf(nombre, sizeof nombre, "tlmp%c0", 'a' + f);
        sLampara[f] = loadSpriteMundo(nombre);
        snprintf(nombre, sizeof nombre, "puff%c0", 'a' + f);
        sHumo[f] = loadSpriteMundo(nombre);
    }
    sColumna = loadSpriteMundo("colua0");
    sStim = loadSpriteMundo("stima0");
    sMedi = loadSpriteMundo("media0");
    for (f = 0; f < 2; f++)
    {
        snprintf(nombre, sizeof nombre, "bar1%c0", 'a' + f);
        sBarril[f] = loadSpriteMundo(nombre);
    }
    for (f = 0; f < 5; f++)
    {
        snprintf(nombre, sizeof nombre, "bexp%c0", 'a' + f);
        sExplosion[f] = loadSpriteMundo(nombre);
    }
    for (f = 0; f < 3; f++)
    {
        snprintf(nombre, sizeof nombre, "blud%c0", 'a' + f);
        sSangre[f] = loadSpriteMundo(nombre);
    }
}

void reiniciarObjetos(void)
{
    nLamparas = 0;
    nBarriles = 0;
    nEfectos = 0;
    nBotiquines = 0;
}

void agregarBotiquin(TipoBotiquin tipo, float x, float z)
{
    Botiquin *b;
    if (nBotiquines >= MAX_BOTIQUINES)
        return;
    b = &botiquines[nBotiquines++];
    b->tipo = tipo;
    b->x = x;
    b->z = z;
    b->fase = aleatorio() * 6.28f;
    b->activo = 1;
}

void recogerBotiquines(void)
{
    int i;
    for (i = 0; i < nBotiquines; i++)
    {
        Botiquin *b = &botiquines[i];
        int cura = b->tipo == BOTIQUIN_GRANDE ? 25 : 10;
        if (!b->activo || salud >= 100 || hypotf(b->x - px, b->z - pz) > RADIO_JUGADOR + 20 * DU)
            continue;
        salud += cura;
        if (salud > 100)
            salud = 100;
        b->activo = 0;
        mostrarMensaje(b->tipo == BOTIQUIN_GRANDE ? "Botiquin (+25 de salud)" : "Estimulante (+10 de salud)");
    }
}

void agregarLampara(TipoLampara tipo, float x, float z)
{
    if (nLamparas >= MAX_LAMPARAS)
        return;
    lamparas[nLamparas].tipo = tipo;
    lamparas[nLamparas].x = x;
    lamparas[nLamparas].z = z;
    nLamparas++;
}

void agregarBarril(float x, float z)
{
    Barril *b;
    if (nBarriles >= MAX_BARRILES)
        return;
    b = &barriles[nBarriles++];
    b->x = x;
    b->z = z;
    b->estado = 1;
    b->cuadro = 0;
    b->tics = 6;
}

void crearEfecto(TipoEfecto tipo, float x, float y, float z)
{
    Efecto *e;
    if (nEfectos >= MAX_EFECTOS)
    {
        memmove(efectos, efectos + 1, sizeof(Efecto) * (MAX_EFECTOS - 1));
        nEfectos--;
    }
    e = &efectos[nEfectos++];
    e->tipo = tipo;
    e->x = x;
    e->y = y;
    e->z = z;
    e->cuadro = 0;
    e->tics = tipo == EF_HUMO ? 4 : 8;
}

void explotarBarril(int i)
{
    if (barriles[i].estado != 1)
        return;
    barriles[i].estado = 2;
    barriles[i].cuadro = 0;
    barriles[i].tics = ticsExplosion[0];
}

static void danioExplosion(const Barril *origen)
{
    int i;
    float d = hypotf(px - origen->x, pz - origen->z);
    if (d < RADIO_EXPLOSION)
        danarJugador((int)((RADIO_EXPLOSION - d) / DU));
    danioRadialEnemigos(origen->x, origen->z, RADIO_EXPLOSION);
    for (i = 0; i < nBarriles; i++)
        if (&barriles[i] != origen && hypotf(barriles[i].x - origen->x, barriles[i].z - origen->z) < RADIO_EXPLOSION)
            explotarBarril(i);
}

float rayoBarriles(float ox, float oz, float dx, float dz, float maxd, int *golpeado)
{
    int i;
    float mejor = maxd;
    *golpeado = -1;
    for (i = 0; i < nBarriles; i++)
    {
        float vx, vz, t, p2, r = BARREL_R * 1.3f;
        if (barriles[i].estado != 1)
            continue;
        vx = barriles[i].x - ox;
        vz = barriles[i].z - oz;
        t = vx * dx + vz * dz;
        if (t <= 0)
            continue;
        p2 = vx * vx + vz * vz - t * t;
        if (p2 < r * r && t < mejor)
        {
            mejor = t;
            *golpeado = i;
        }
    }
    return mejor;
}

void actualizarObjetos(float tics)
{
    int i, j = 0;
    for (i = 0; i < nBarriles; i++)
    {
        Barril *b = &barriles[i];
        if (!b->estado)
            continue;
        b->tics -= tics;
        if (b->tics > 0)
            continue;
        if (b->estado == 1)
        {
            b->cuadro ^= 1;
            b->tics += 6;
        }
        else
        {
            b->cuadro++;
            if (b->cuadro == 3)
                danioExplosion(b);
            if (b->cuadro >= 5)
                b->estado = 0;
            else
                b->tics += ticsExplosion[b->cuadro];
        }
    }
    for (i = 0; i < nEfectos; i++)
    {
        Efecto *e = &efectos[i];
        int total = e->tipo == EF_HUMO ? 4 : 3;
        e->tics -= tics;
        if (e->tics <= 0)
        {
            e->cuadro++;
            e->tics += e->tipo == EF_HUMO ? 4 : 8;
        }
        if (e->cuadro < total)
            efectos[j++] = *e;
    }
    nEfectos = j;
}

static void empujar(float x, float z, float radio)
{
    float dx = px - x, dz = pz - z, d = sqrtf(dx * dx + dz * dz), m = RADIO_JUGADOR + radio;
    if (d < m && d > 1e-4f)
    {
        px = x + dx / d * m;
        pz = z + dz / d * m;
    }
}

void empujarJugadorObjetos(void)
{
    int i;
    for (i = 0; i < nLamparas; i++)
        empujar(lamparas[i].x, lamparas[i].z, RADIO_LAMPARA);
    for (i = 0; i < nBarriles; i++)
        if (barriles[i].estado == 1)
            empujar(barriles[i].x, barriles[i].z, BARREL_R);
}

void dibujarObjetos(void)
{
    int i, cuadroLampara = (int)(tiempoJuego * MOV_VEL_TIC / 4) & 3;
    glColor3f(1, 1, 1);
    for (i = 0; i < nLamparas; i++)
    {
        if (lamparas[i].tipo == LAMPARA_ALTA)
            drawBillboard(&sLampara[cuadroLampara], lamparas[i].x, 0, lamparas[i].z, 1.0f);
        else
            drawBillboard(&sColumna, lamparas[i].x, 0, lamparas[i].z, 1.0f);
    }
    for (i = 0; i < nBarriles; i++)
    {
        if (barriles[i].estado == 1)
            colorSprite(barriles[i].x, 0.6f, barriles[i].z);
        else
            glColor3f(1, 1, 1);
        if (barriles[i].estado == 1)
            drawBillboard(&sBarril[barriles[i].cuadro], barriles[i].x, 0, barriles[i].z, 1.0f);
        else if (barriles[i].estado == 2)
            drawBillboard(&sExplosion[barriles[i].cuadro], barriles[i].x, 0, barriles[i].z, 1.0f);
    }
    for (i = 0; i < nBotiquines; i++)
    {
        float flota = 0.08f + 0.08f * sinf(tiempoJuego * 3.0f + botiquines[i].fase);
        if (!botiquines[i].activo)
            continue;
        colorSprite(botiquines[i].x, 0.6f, botiquines[i].z);
        drawBillboard(botiquines[i].tipo == BOTIQUIN_GRANDE ? &sMedi : &sStim, botiquines[i].x, flota, botiquines[i].z, 1.0f);
    }
    for (i = 0; i < nEfectos; i++)
    {
        colorSprite(efectos[i].x, efectos[i].y, efectos[i].z);
        if (efectos[i].tipo == EF_HUMO)
            drawBillboard(&sHumo[efectos[i].cuadro], efectos[i].x, efectos[i].y, efectos[i].z, 1.0f);
        else
            drawBillboard(&sSangre[2 - efectos[i].cuadro], efectos[i].x, efectos[i].y, efectos[i].z, 1.0f);
    }
}

void lucesObjetos(void)
{
    int i;
    for (i = 0; i < nLamparas; i++)
    {
        if (lamparas[i].tipo == LAMPARA_ALTA)
            agregarLuz(lamparas[i].x, 2.3f, lamparas[i].z, 1.0f, 0.92f, 0.75f, 9.0f, 1.1f);
        else
            agregarLuz(lamparas[i].x, 1.2f, lamparas[i].z, 0.6f, 0.8f, 1.0f, 6.0f, 0.8f);
    }
    for (i = 0; i < nBotiquines; i++)
        if (botiquines[i].activo)
            agregarLuz(botiquines[i].x, 0.6f, botiquines[i].z, 1.0f, 0.35f, 0.35f, 3.0f,
                       0.8f + 0.2f * sinf(tiempoJuego * 3.0f + botiquines[i].fase));
    for (i = 0; i < nBarriles; i++)
        if (barriles[i].estado == 2)
            agregarLuz(barriles[i].x, 1.0f, barriles[i].z, 1.0f, 0.55f, 0.2f, 4.0f + barriles[i].cuadro * 1.5f, 2.0f);
}
