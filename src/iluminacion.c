#include "iluminacion.h"
#include "escenario.h"
#define MAX_LUCES 64
#define LINTERNA_ALCANCE 15.0f
#define LINTERNA_COS_INTERIOR 0.93f
#define LINTERNA_COS_EXTERIOR 0.80f

typedef struct
{
    float x, y, z, r, g, b, radio, intensidad;
} Luz;

float luzAmbiente = 1.0f;
static Luz luces[MAX_LUCES];
static int nLuces;
static int linternaActiva;
static int sinSombras;
static float lx, ly, lz, ldx, ldy, ldz;

void luzSinSombra(float x, float y, float z, float nx, float ny, float nz, float out[3]);
void limpiarLuces(void);
void agregarLuz(float x, float y, float z, float r, float g, float b, float radio, float intensidad);
void configurarLinterna(int activa, float x, float y, float z, float dx, float dy, float dz);
static void puntoPrueba(float x, float z, float ox, float oz, float desdeX, float desdeZ, float *qx, float *qz);
static float lambert(float nx, float ny, float nz, float dx, float dy, float dz, float d);
static void sumarLinterna(float x, float y, float z, float nx, float ny, float nz, float ox, float oz, float out[3]);
void luzEn(float x, float y, float z, float nx, float ny, float nz, float ox, float oz, float out[3]);
void colorIluminado(float r, float g, float b, const float luz[3]);
void colorSprite(float x, float y, float z);

void luzSinSombra(float x, float y, float z, float nx, float ny, float nz, float out[3])
{
    sinSombras = 1;
    luzEn(x, y, z, nx, ny, nz, 0, 0, out);
    sinSombras = 0;
}

void limpiarLuces(void)
{
    nLuces = 0;
}

void agregarLuz(float x, float y, float z, float r, float g, float b, float radio, float intensidad)
{
    Luz *l;
    if (nLuces >= MAX_LUCES || intensidad <= 0)
        return;
    l = &luces[nLuces++];
    l->x = x;
    l->y = y;
    l->z = z;
    l->r = r;
    l->g = g;
    l->b = b;
    l->radio = radio;
    l->intensidad = intensidad;
}

void configurarLinterna(int activa, float x, float y, float z, float dx, float dy, float dz)
{
    float len = sqrtf(dx * dx + dy * dy + dz * dz);
    linternaActiva = activa;
    lx = x;
    ly = y;
    lz = z;
    ldx = dx / len;
    ldy = dy / len;
    ldz = dz / len;
}

static void puntoPrueba(float x, float z, float ox, float oz, float desdeX, float desdeZ, float *qx, float *qz)
{
    if (ox != 0 || oz != 0)
    {
        *qx = x + ox;
        *qz = z + oz;
    }
    else
    {
        float hx = x - desdeX, hz = z - desdeZ, hl = sqrtf(hx * hx + hz * hz) + 1e-4f;
        *qx = x + hx / hl * 0.02f;
        *qz = z + hz / hl * 0.02f;
    }
}

static float lambert(float nx, float ny, float nz, float dx, float dy, float dz, float d)
{
    float l;
    if (nx == 0 && ny == 0 && nz == 0)
        return 1.0f;
    l = (nx * dx + ny * dy + nz * dz) / d;
    return 0.25f + 0.75f * (l > 0 ? l : 0);
}

static void sumarLinterna(float x, float y, float z, float nx, float ny, float nz, float ox, float oz, float out[3])
{
    float vx = x - lx, vy = y - ly, vz = z - lz;
    float d = sqrtf(vx * vx + vy * vy + vz * vz) + 1e-4f;
    float cosAng, foco, at, qx, qz, parpadeo, k;
    if (d > LINTERNA_ALCANCE)
        return;
    cosAng = (vx * ldx + vy * ldy + vz * ldz) / d;
    if (d < 2.5f)
    {
        float derrame = (1.0f - d / 2.5f) * 0.22f;
        out[0] += derrame;
        out[1] += derrame * 0.95f;
        out[2] += derrame * 0.85f;
    }
    if (cosAng < LINTERNA_COS_EXTERIOR)
        return;
    if (!sinSombras)
    {
        puntoPrueba(x, z, ox, oz, lx, lz, &qx, &qz);
        if (!lineaDeVista(lx, lz, qx, qz))
            return;
    }
    foco = (cosAng - LINTERNA_COS_EXTERIOR) / (LINTERNA_COS_INTERIOR - LINTERNA_COS_EXTERIOR);
    if (foco > 1)
        foco = 1;
    foco = foco * foco * (3 - 2 * foco);
    at = 1.0f - d / LINTERNA_ALCANCE;
    parpadeo = 0.96f + 0.04f * sinf(tiempoJuego * 37.0f) * sinf(tiempoJuego * 13.0f);
    k = 1.9f * foco * at * parpadeo * lambert(nx, ny, nz, -vx, -vy, -vz, d);
    out[0] += k;
    out[1] += k * 0.93f;
    out[2] += k * 0.78f;
}

void luzEn(float x, float y, float z, float nx, float ny, float nz, float ox, float oz, float out[3])
{
    int i;
    out[0] = out[1] = out[2] = luzAmbiente;
    for (i = 0; i < nLuces; i++)
    {
        const Luz *l = &luces[i];
        float dx = l->x - x, dy = l->y - y, dz = l->z - z;
        float d2 = dx * dx + dy * dy + dz * dz, d, a, qx, qz;
        if (d2 >= l->radio * l->radio)
            continue;
        d = sqrtf(d2) + 1e-4f;
        if (!sinSombras)
        {
            puntoPrueba(x, z, ox, oz, l->x, l->z, &qx, &qz);
            if (!lineaDeVista(l->x, l->z, qx, qz))
                continue;
        }
        a = 1.0f - d / l->radio;
        a *= a * l->intensidad * lambert(nx, ny, nz, dx, dy, dz, d);
        out[0] += l->r * a;
        out[1] += l->g * a;
        out[2] += l->b * a;
    }
    if (linternaActiva)
        sumarLinterna(x, y, z, nx, ny, nz, ox, oz, out);
}

void colorIluminado(float r, float g, float b, const float luz[3])
{
    r *= luz[0];
    g *= luz[1];
    b *= luz[2];
    glColor3f(r > 1 ? 1 : r, g > 1 ? 1 : g, b > 1 ? 1 : b);
}

void colorSprite(float x, float y, float z)
{
    float luz[3];
    luzEn(x, y, z, 0, 0, 0, 0, 0, luz);
    colorIluminado(1, 1, 1, luz);
}
