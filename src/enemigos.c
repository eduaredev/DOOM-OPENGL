#include "enemigos.h"
#include "sprite.h"
#include "escenario.h"
#include "niveles.h"
#include "iluminacion.h"
#define MAX_ENEMIGOS 128
#define MAX_BOLAS 32
#define RADIO_ENEMIGO (20.0f * DU)

typedef struct
{
    int vida, probDolor;
    float velocidad;
    int cuadroDolor;
    int cuadroAtaque[3], ticsAtaque[3];
    int pasoDisparo, pasoBrillo;
    Sprite rot[8][8];
    Sprite muerte[5];
} DatosEnemigo;

typedef struct
{
    float x, y, z, vx, vz, tics;
    int viva, cuadro, danio;
} Bola;

static DatosEnemigo datos[3];
static float velocidadAcechador = 3.0f;
static int flujo[MAX_MAPA_H][MAX_MAPA_W];
static Enemigo enemigos[MAX_ENEMIGOS];
static int nEnemigos;
static Bola bolas[MAX_BOLAS];
static int nBolas;
static Sprite sBola[5];

void cargarEnemigos(void);
void reiniciarEnemigos(void);
void acelerarAcechador(void);
float distanciaAcechador(void);
void agregarEnemigo(TipoEnemigo tipo, float x, float z);
void agregarGuardian(float x, float z, int llave);
static int teVe(const Enemigo *e);
Enemigo *obtenerEnemigo(int i);
int enemigosTotales(void);
int enemigosVivos(void);
static float anguloDoom(float dx, float dz);
static void lanzarBola(float x, float z, float tx, float tz, int danio);
void danarEnemigo(int i, int danio);
void despertarEnemigos(float x, float z, float radio);
void danioRadialEnemigos(float x, float z, float radio);
float rayoEnemigos(float ox, float oz, float dx, float dz, float maxd, int *golpeado);
void empujarJugadorEnemigos(void);
static void disparoEnemigo(Enemigo *e);
static void calcularFlujo(void);
static void moverEnemigo(Enemigo *e, float dt);
static void separarEnemigos(void);
static void actualizarBolas(float tics, float dt);
void actualizarEnemigos(float tics, float dt);
static int rotacion(const Enemigo *e);
void dibujarEnemigos(void);
void lucesEnemigos(void);

void cargarEnemigos(void)
{
    char nombre[16];
    int f;
    DatosEnemigo *z = &datos[ET_ZOMBIE];
    DatosEnemigo *im = &datos[ET_IMP];

    z->vida = 20;
    z->probDolor = 200;
    z->velocidad = 2.6f;
    z->cuadroDolor = 6;
    z->cuadroAtaque[0] = 4;
    z->cuadroAtaque[1] = 5;
    z->cuadroAtaque[2] = 4;
    z->ticsAtaque[0] = 10;
    z->ticsAtaque[1] = 8;
    z->ticsAtaque[2] = 8;
    z->pasoDisparo = 1;
    z->pasoBrillo = 1;
    for (f = 0; f < 7; f++)
        cargarRotaciones("poss", (char)('a' + f), z->rot[f]);
    for (f = 0; f < 5; f++)
    {
        snprintf(nombre, sizeof nombre, "poss%c0", 'h' + f);
        z->muerte[f] = loadSpriteMundo(nombre);
    }

    im->vida = 60;
    im->probDolor = 200;
    im->velocidad = 2.6f;
    im->cuadroDolor = 7;
    im->cuadroAtaque[0] = 4;
    im->cuadroAtaque[1] = 5;
    im->cuadroAtaque[2] = 6;
    im->ticsAtaque[0] = 8;
    im->ticsAtaque[1] = 8;
    im->ticsAtaque[2] = 6;
    im->pasoDisparo = 2;
    im->pasoBrillo = -1;
    for (f = 0; f < 8; f++)
        cargarRotaciones("troo", (char)('a' + f), im->rot[f]);
    for (f = 0; f < 5; f++)
    {
        snprintf(nombre, sizeof nombre, "troo%c0", 'i' + f);
        im->muerte[f] = loadSpriteMundo(nombre);
    }

    datos[ET_ACECHADOR] = *im;
    datos[ET_ACECHADOR].vida = 1000000;
    datos[ET_ACECHADOR].probDolor = 0;
    datos[ET_ACECHADOR].velocidad = 3.0f;

    for (f = 0; f < 5; f++)
    {
        snprintf(nombre, sizeof nombre, "bal1%c0", 'a' + f);
        sBola[f] = loadSpriteMundo(nombre);
    }
}

void reiniciarEnemigos(void)
{
    nEnemigos = 0;
    nBolas = 0;
    velocidadAcechador = 3.0f;
}

void acelerarAcechador(void)
{
    velocidadAcechador += 0.6f;
}

float distanciaAcechador(void)
{
    int i;
    for (i = 0; i < nEnemigos; i++)
        if (enemigos[i].tipo == ET_ACECHADOR)
            return hypotf(enemigos[i].x - px, enemigos[i].z - pz);
    return -1.0f;
}

void agregarEnemigo(TipoEnemigo tipo, float x, float z)
{
    Enemigo *e;
    if (nEnemigos >= MAX_ENEMIGOS)
        return;
    e = &enemigos[nEnemigos++];
    memset(e, 0, sizeof *e);
    e->tipo = tipo;
    e->x = x;
    e->z = z;
    e->vida = datos[tipo].vida;
    e->estado = E_QUIETO;
    e->ang = aleatorio() * 2 * PI;
    e->inicioX = x;
    e->inicioZ = z;
    e->llave = -1;
    e->escala = tipo == ET_ACECHADOR ? 1.35f : 1.0f;
    if (tipo == ET_ACECHADOR)
    {
        e->estado = E_PERSEGUIR;
        e->espera = 4.0f;
    }
}

void agregarGuardian(float x, float z, int llave)
{
    Enemigo *e;
    agregarEnemigo(ET_IMP, x, z);
    e = &enemigos[nEnemigos - 1];
    e->vida = 120;
    e->llave = llave;
    e->escala = 1.25f;
}

static int teVe(const Enemigo *e)
{
    float dist = hypotf(px - e->x, pz - e->z);
    if (jugadorInvisible() || jugadorEnOscuridadTotal())
        return 0;
    if (jugadorOculto() && dist > 2.5f)
        return 0;
    return 1;
}

Enemigo *obtenerEnemigo(int i)
{
    return &enemigos[i];
}

int enemigosTotales(void)
{
    return nEnemigos;
}

int enemigosVivos(void)
{
    int i, n = 0;
    for (i = 0; i < nEnemigos; i++)
        if (enemigos[i].estado < E_MURIENDO && enemigos[i].tipo != ET_ACECHADOR)
            n++;
    return n;
}

static float anguloDoom(float dx, float dz)
{
    return atan2f(-dz, dx);
}

static void lanzarBola(float x, float z, float tx, float tz, int danio)
{
    Bola *b;
    float a;
    if (nBolas >= MAX_BOLAS)
        return;
    a = atan2f(tz - z, tx - x);
    b = &bolas[nBolas++];
    b->x = x + cosf(a) * 0.7f;
    b->z = z + sinf(a) * 0.7f;
    b->y = ALTURA_OJO - 0.3f;
    b->vx = cosf(a) * 10.0f;
    b->vz = sinf(a) * 10.0f;
    b->viva = 1;
    b->cuadro = 0;
    b->tics = 4;
    b->danio = danio;
}

void danarEnemigo(int i, int danio)
{
    Enemigo *e = &enemigos[i];
    if (e->estado >= E_MURIENDO || e->tipo == ET_ACECHADOR)
        return;
    e->vida -= danio;
    if (e->vida <= 0)
    {
        e->estado = E_MURIENDO;
        e->cuadro = 0;
        e->tics = 5;
        if (e->llave >= 0)
        {
            enemigoSoltoLlave(e->llave, e->x, e->z);
            e->llave = -1;
        }
        return;
    }
    if (e->estado == E_QUIETO)
        e->estado = E_PERSEGUIR;
    if (rand() % 256 < datos[e->tipo].probDolor)
    {
        e->estado = E_DOLOR;
        e->tics = 6;
    }
}

void despertarEnemigos(float x, float z, float radio)
{
    int i;
    for (i = 0; i < nEnemigos; i++)
        if (enemigos[i].estado == E_QUIETO && hypotf(enemigos[i].x - x, enemigos[i].z - z) < radio && lineaDeVista(x, z, enemigos[i].x, enemigos[i].z))
            enemigos[i].estado = E_PERSEGUIR;
}

void danioRadialEnemigos(float x, float z, float radio)
{
    int i;
    for (i = 0; i < nEnemigos; i++)
    {
        float d = hypotf(enemigos[i].x - x, enemigos[i].z - z);
        if (d < radio && lineaDeVista(x, z, enemigos[i].x, enemigos[i].z))
            danarEnemigo(i, (int)((radio - d) / DU));
    }
}

float rayoEnemigos(float ox, float oz, float dx, float dz, float maxd, int *golpeado)
{
    int i;
    float mejor = maxd;
    *golpeado = -1;
    for (i = 0; i < nEnemigos; i++)
    {
        float vx, vz, t, p2, r = RADIO_ENEMIGO * 1.3f;
        if (enemigos[i].estado >= E_MURIENDO || enemigos[i].tipo == ET_ACECHADOR)
            continue;
        vx = enemigos[i].x - ox;
        vz = enemigos[i].z - oz;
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

void empujarJugadorEnemigos(void)
{
    int i;
    for (i = 0; i < nEnemigos; i++)
    {
        float dx, dz, d, m = RADIO_JUGADOR + RADIO_ENEMIGO;
        if (enemigos[i].estado >= E_MURIENDO || enemigos[i].tipo == ET_ACECHADOR)
            continue;
        dx = px - enemigos[i].x;
        dz = pz - enemigos[i].z;
        d = sqrtf(dx * dx + dz * dz);
        if (d < m && d > 1e-4f)
        {
            px = enemigos[i].x + dx / d * m;
            pz = enemigos[i].z + dz / d * m;
        }
    }
}

static void disparoEnemigo(Enemigo *e)
{
    float dist = hypotf(px - e->x, pz - e->z);
    if (!teVe(e))
        return;
    if (e->tipo == ET_ZOMBIE)
    {
        float prob = 0.9f - dist * 0.035f;
        if (prob < 0.25f)
            prob = 0.25f;
        e->luzDisparo = 4;
        if (!lineaDeVista(e->x, e->z, px, pz))
            return;
        if (aleatorio() < prob)
            danarJugador(3 * (rand() % 5 + 1));
    }
    else
    {
        if (dist < 1.7f)
            danarJugador(3 * (rand() % 8 + 1));
        else
            lanzarBola(e->x, e->z, px, pz, 3 * (rand() % 8 + 1));
    }
}

static void calcularFlujo(void)
{
    static int colaX[MAX_MAPA_W * MAX_MAPA_H], colaZ[MAX_MAPA_W * MAX_MAPA_H];
    static const int DX[4] = {1, -1, 0, 0}, DZ[4] = {0, 0, 1, -1};
    int inicio = 0, fin = 0, x, z, k;
    for (z = 0; z < mapaH; z++)
        for (x = 0; x < mapaW; x++)
            flujo[z][x] = 9999;
    x = celdaDe(px);
    z = celdaDe(pz);
    if (x < 0 || z < 0 || x >= mapaW || z >= mapaH)
        return;
    flujo[z][x] = 0;
    colaX[fin] = x;
    colaZ[fin++] = z;
    while (inicio < fin)
    {
        int cx = colaX[inicio], cz = colaZ[inicio++];
        for (k = 0; k < 4; k++)
        {
            int nx = cx + DX[k], nz = cz + DZ[k];
            if (esPared(nx, nz) || flujo[nz][nx] != 9999)
                continue;
            flujo[nz][nx] = flujo[cz][cx] + 1;
            colaX[fin] = nx;
            colaZ[fin++] = nz;
        }
    }
}

static void moverEnemigo(Enemigo *e, float dt)
{
    static const int DX[4] = {1, -1, 0, 0}, DZ[4] = {0, 0, 1, -1};
    float tx = px, tz = pz, dx, dz, d;
    float dist = hypotf(px - e->x, pz - e->z);
    int ve = lineaDeVista(e->x, e->z, px, pz);
    if (!ve)
    {
        int cx = celdaDe(e->x), cz = celdaDe(e->z), k, mejor, bx = cx, bz = cz;
        if (cx < 0 || cz < 0 || cx >= mapaW || cz >= mapaH)
            return;
        mejor = flujo[cz][cx];
        for (k = 0; k < 4; k++)
        {
            int nx = cx + DX[k], nz = cz + DZ[k];
            if (!esPared(nx, nz) && flujo[nz][nx] < mejor)
            {
                mejor = flujo[nz][nx];
                bx = nx;
                bz = nz;
            }
        }
        tx = (bx + 0.5f) * CELDA;
        tz = (bz + 0.5f) * CELDA;
    }
    dx = tx - e->x;
    dz = tz - e->z;
    d = sqrtf(dx * dx + dz * dz);
    if (ve && dist < 1.4f)
    {
        e->ang = anguloDoom(px - e->x, pz - e->z);
        return;
    }
    if (d > 0.01f)
    {
        float vel = e->tipo == ET_ACECHADOR ? velocidadAcechador : datos[e->tipo].velocidad;
        e->x += dx / d * vel * dt;
        e->z += dz / d * vel * dt;
        e->ang = anguloDoom(dx, dz);
    }
    colisionBordes(&e->x, &e->z, RADIO_ENEMIGO);
}

static void separarEnemigos(void)
{
    int i, j;
    for (i = 0; i < nEnemigos; i++)
        for (j = i + 1; j < nEnemigos; j++)
        {
            Enemigo *a = &enemigos[i], *b = &enemigos[j];
            float dx, dz, d, r = 2 * RADIO_ENEMIGO;
            if (a->estado >= E_MURIENDO || b->estado >= E_MURIENDO || a->tipo == ET_ACECHADOR || b->tipo == ET_ACECHADOR)
                continue;
            dx = b->x - a->x;
            dz = b->z - a->z;
            d = sqrtf(dx * dx + dz * dz);
            if (d < r && d > 1e-4f)
            {
                float empuje = (r - d) * 0.5f;
                a->x -= dx / d * empuje;
                a->z -= dz / d * empuje;
                b->x += dx / d * empuje;
                b->z += dz / d * empuje;
            }
        }
}

static void actualizarBolas(float tics, float dt)
{
    int i, j = 0;
    for (i = 0; i < nBolas; i++)
    {
        Bola *b = &bolas[i];
        if (b->viva == 1)
        {
            float nx = b->x + b->vx * dt, nz = b->z + b->vz * dt;
            b->tics -= tics;
            if (b->tics <= 0)
            {
                b->cuadro ^= 1;
                b->tics += 4;
            }
            if (esPared(celdaDe(nx), celdaDe(nz)))
            {
                b->viva = 2;
                b->cuadro = 2;
                b->tics = 6;
            }
            else if (hypotf(nx - px, nz - pz) < RADIO_JUGADOR + 0.25f)
            {
                danarJugador(b->danio);
                b->viva = 2;
                b->cuadro = 2;
                b->tics = 6;
            }
            else
            {
                b->x = nx;
                b->z = nz;
            }
        }
        else if (b->viva == 2)
        {
            b->tics -= tics;
            if (b->tics <= 0)
            {
                b->cuadro++;
                if (b->cuadro > 4)
                    b->viva = 0;
                else
                    b->tics += 6;
            }
        }
        if (b->viva)
            bolas[j++] = *b;
    }
    nBolas = j;
}

void actualizarEnemigos(float tics, float dt)
{
    int i;
    calcularFlujo();
    for (i = 0; i < nEnemigos; i++)
    {
        Enemigo *e = &enemigos[i];
        const DatosEnemigo *d = &datos[e->tipo];
        float dist = hypotf(px - e->x, pz - e->z);
        if (e->luzDisparo > 0)
            e->luzDisparo -= tics;
        if (e->tipo == ET_ACECHADOR)
        {
            if (e->espera > 0)
            {
                e->espera -= dt;
                continue;
            }
            if (!teVe(e))
                continue;
            moverEnemigo(e, dt);
            e->ticsCaminar -= tics;
            if (e->ticsCaminar <= 0)
            {
                e->cuadro = (e->cuadro + 1) & 3;
                e->ticsCaminar = 3;
            }
            if (dist < 1.5f)
            {
                danarJugador(30);
                mostrarMensaje("El acechador te alcanzó. Se esconde de nuevo...");
                e->x = e->inicioX;
                e->z = e->inicioZ;
                e->espera = 3.0f;
            }
            continue;
        }
        switch (e->estado)
        {
        case E_QUIETO:
            if (teVe(e) && dist < 14.0f && lineaDeVista(e->x, e->z, px, pz))
                e->estado = E_PERSEGUIR;
            break;
        case E_PERSEGUIR:
            if (!teVe(e))
                break;
            moverEnemigo(e, dt);
            e->ticsCaminar -= tics;
            if (e->ticsCaminar <= 0)
            {
                e->cuadro = (e->cuadro + 1) & 3;
                e->ticsCaminar = 4;
            }
            if (dist < 20.0f && aleatorio() < tics / (e->tipo == ET_IMP ? 35.0f : 45.0f) && lineaDeVista(e->x, e->z, px, pz))
            {
                e->estado = E_ATACAR;
                e->paso = 0;
                e->tics = (float)d->ticsAtaque[0];
            }
            break;
        case E_ATACAR:
            e->ang = anguloDoom(px - e->x, pz - e->z);
            e->tics -= tics;
            if (e->tics <= 0)
            {
                e->paso++;
                if (e->paso >= 3)
                    e->estado = E_PERSEGUIR;
                else
                {
                    e->tics = (float)d->ticsAtaque[e->paso];
                    if (e->paso == d->pasoDisparo)
                        disparoEnemigo(e);
                }
            }
            break;
        case E_DOLOR:
            e->tics -= tics;
            if (e->tics <= 0)
                e->estado = E_PERSEGUIR;
            break;
        case E_MURIENDO:
            e->tics -= tics;
            if (e->tics <= 0)
            {
                e->cuadro++;
                if (e->cuadro >= 4)
                {
                    e->cuadro = 4;
                    e->estado = E_MUERTO;
                }
                else
                    e->tics = 5;
            }
            break;
        case E_MUERTO:
            break;
        }
    }
    separarEnemigos();
    actualizarBolas(tics, dt);
}

static int rotacion(const Enemigo *e)
{
    float a = anguloDoom(e->x - px, e->z - pz) - e->ang + PI * 9.0f / 8.0f;
    int r = (int)floorf(a / (PI / 4));
    return ((r % 8) + 8) % 8;
}

void dibujarEnemigos(void)
{
    int i;
    for (i = 0; i < nEnemigos; i++)
    {
        Enemigo *e = &enemigos[i];
        const DatosEnemigo *d = &datos[e->tipo];
        int r = rotacion(e);
        const Sprite *s;
        switch (e->estado)
        {
        case E_QUIETO:
            s = &d->rot[0][r];
            break;
        case E_PERSEGUIR:
            s = &d->rot[e->cuadro][r];
            break;
        case E_ATACAR:
            s = &d->rot[d->cuadroAtaque[e->paso]][r];
            break;
        case E_DOLOR:
            s = &d->rot[d->cuadroDolor][r];
            break;
        default:
            s = &d->muerte[e->cuadro > 4 ? 4 : e->cuadro];
            break;
        }
        if (e->tipo == ET_ACECHADOR)
        {
            float luz[3];
            luzEn(e->x, 1.2f, e->z, 0, 0, 0, 0, 0, luz);
            colorIluminado(0.45f, 0.2f, 0.22f, luz);
            drawBillboard(&d->rot[e->espera > 0 ? 0 : e->cuadro][r], e->x, 0, e->z, 1.35f);
            continue;
        }
        if (e->estado == E_ATACAR && e->paso == d->pasoBrillo)
            glColor3f(1.0f, 1.0f, 0.85f);
        else if (e->llave >= 0)
        {
            float luz[3];
            luzEn(e->x, 0.8f, e->z, 0, 0, 0, 0, 0, luz);
            colorIluminado(0.75f, 0.85f, 1.25f, luz);
        }
        else
            colorSprite(e->x, 0.8f, e->z);
        drawBillboard(s, e->x, 0, e->z, e->escala > 0 ? e->escala : 1.0f);
    }
    glColor3f(1, 1, 1);
    for (i = 0; i < nBolas; i++)
        drawBillboard(&sBola[bolas[i].cuadro], bolas[i].x, bolas[i].y, bolas[i].z, 1.0f);
}

void lucesEnemigos(void)
{
    int i;
    for (i = 0; i < nBolas; i++)
        agregarLuz(bolas[i].x, bolas[i].y, bolas[i].z, 1.0f, 0.5f, 0.15f, 4.0f, 1.5f);
    for (i = 0; i < nEnemigos; i++)
        if (enemigos[i].llave >= 0 && enemigos[i].estado < E_MURIENDO)
            agregarLuz(enemigos[i].x, 1.0f, enemigos[i].z, 0.3f, 0.5f, 1.0f, 3.5f, 1.0f + 0.3f * sinf(tiempoJuego * 4.0f));
    for (i = 0; i < nEnemigos; i++)
        if (enemigos[i].tipo == ET_ACECHADOR)
            agregarLuz(enemigos[i].x, 1.6f, enemigos[i].z, 1.0f, 0.1f, 0.05f, 2.6f, 0.45f + 0.15f * sinf(tiempoJuego * 5.0f));
    for (i = 0; i < nEnemigos; i++)
        if (enemigos[i].luzDisparo > 0)
            agregarLuz(enemigos[i].x, ALTURA_OJO, enemigos[i].z, 1.0f, 0.8f, 0.4f, 7.0f, 1.3f);
}
