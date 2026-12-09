#include "escenario.h"
#include "niveles.h"
#include "iluminacion.h"

#define MAX_SUB 4
#define FILAS_PARED 8

static float luzPiso[MAX_MAPA_H * MAX_SUB + 1][MAX_MAPA_W * MAX_SUB + 1][3];
static float luzTecho[MAX_MAPA_H * MAX_SUB + 1][MAX_MAPA_W * MAX_SUB + 1][3];

float rayoPared(float x, float z, float dx, float dz, float maxd, int *hcx, int *hcz);
float distanciaPared(float x, float z, float dx, float dz);
int lineaDeVista(float x0, float z0, float x1, float z1);
void colisionBordes(float *x, float *z, float radio);
static int lejos(float x, float z);
static void calcularLuz(float x, float y, float z, float nx, float ny, float nz, float ox, float oz, float out[3]);
static int tocaAbierta(int vx, int vz, int sub);
void dibujartyp(void);
void dibujarporsegmentos(float ax, float az, float bx, float bz, int r, int g, int b);
void dibujarDigito(float cx, float cy, float cz, float rx, float rz, float tam, int d);
static void dibujarPanelPuerta(float ax, float az, float bx, float bz, char c);
static void dibujarRejas(float ax, float az, float bx, float bz);
static void caraPared(int cx, int cz, int dx, int dz);
void dibujarParedes(void);

float rayoPared(float x, float z, float dx, float dz, float maxd, int *hcx, int *hcz)
{
    int cx = celdaDe(x), cz = celdaDe(z);
    int sx = dx > 0 ? 1 : -1, sz = dz > 0 ? 1 : -1;
    float tdx = dx != 0 ? fabsf(CELDA / dx) : 1e30f;
    float tdz = dz != 0 ? fabsf(CELDA / dz) : 1e30f;
    float nx = dx > 0 ? ((cx + 1) * CELDA - x) / dx : dx < 0 ? (cx * CELDA - x) / dx
                                                             : 1e30f;
    float nz = dz > 0 ? ((cz + 1) * CELDA - z) / dz : dz < 0 ? (cz * CELDA - z) / dz
                                                             : 1e30f;
    for (;;)
    {
        float t;
        if (nx < nz)
        {
            t = nx;
            nx += tdx;
            cx += sx;
        }
        else
        {
            t = nz;
            nz += tdz;
            cz += sz;
        }
        if (t >= maxd)
        {
            if (hcx)
                *hcx = -1;
            return maxd;
        }
        if (esPared(cx, cz))
        {
            if (hcx)
            {
                *hcx = cx;
                *hcz = cz;
            }
            return t;
        }
    }
}

float distanciaPared(float x, float z, float dx, float dz)
{
    return rayoPared(x, z, dx, dz, 200.0f, NULL, NULL);
}

int lineaDeVista(float x0, float z0, float x1, float z1)
{
    int cx = celdaDe(x0), cz = celdaDe(z0), ex = celdaDe(x1), ez = celdaDe(z1), guardia = 0;
    float dx = x1 - x0, dz = z1 - z0;
    int sx = dx > 0 ? 1 : -1, sz = dz > 0 ? 1 : -1;
    float tdx = dx != 0 ? fabsf(CELDA / dx) : 1e30f;
    float tdz = dz != 0 ? fabsf(CELDA / dz) : 1e30f;
    float nx = dx > 0 ? ((cx + 1) * CELDA - x0) / dx : dx < 0 ? (cx * CELDA - x0) / dx
                                                              : 1e30f;
    float nz = dz > 0 ? ((cz + 1) * CELDA - z0) / dz : dz < 0 ? (cz * CELDA - z0) / dz
                                                              : 1e30f;
    while (!(cx == ex && cz == ez) && guardia++ < 96)
    {
        if (nx < nz)
        {
            nx += tdx;
            cx += sx;
        }
        else
        {
            nz += tdz;
            cz += sz;
        }
        if (cx == ex && cz == ez)
            return 1;
        if (esPared(cx, cz))
            return 0;
    }
    return 1;
}

void colisionBordes(float *x, float *z, float radio)
{
    int cx = celdaDe(*x), cz = celdaDe(*z), i, j;
    for (j = cz - 1; j <= cz + 1; j++)
        for (i = cx - 1; i <= cx + 1; i++)
        {
            float qx, qz, dx, dz, d;
            if (!esPared(i, j))
                continue;
            qx = fmaxf(i * CELDA, fminf(*x, (i + 1) * CELDA));
            qz = fmaxf(j * CELDA, fminf(*z, (j + 1) * CELDA));
            dx = *x - qx;
            dz = *z - qz;
            d = sqrtf(dx * dx + dz * dz);
            if (d < radio && d > 1e-5f)
            {
                *x = qx + dx / d * radio;
                *z = qz + dz / d * radio;
            }
        }
}

static int lejos(float x, float z)
{
    float lim = nivel->niebla > 0 ? nivel->niebla + 3.0f : 1e9f;
    return fabsf(x - px) > lim || fabsf(z - pz) > lim;
}

static void calcularLuz(float x, float y, float z, float nx, float ny, float nz, float ox, float oz, float out[3])
{
    if (lejos(x, z))
    {
        out[0] = out[1] = out[2] = luzAmbiente;
        return;
    }
    luzEn(x, y, z, nx, ny, nz, ox, oz, out);
}

static int tocaAbierta(int vx, int vz, int sub)
{
    int cx = vx > 0 ? (vx - 1) / sub : 0, cz = vz > 0 ? (vz - 1) / sub : 0;
    int cx2 = vx / sub, cz2 = vz / sub;
    return !esPared(cx, cz) || !esPared(cx2, cz) || !esPared(cx, cz2) || !esPared(cx2, cz2);
}

void dibujartyp(void)
{
    int sub = nivel->subdivision, vx, vz, cx, cz, i, j;
    float s = CELDA / sub;
    const float *A = nivel->pisoA, *B = nivel->pisoB, *T = nivel->techo;

    for (vz = 0; vz <= mapaH * sub; vz++)
        for (vx = 0; vx <= mapaW * sub; vx++)
        {
            if (!tocaAbierta(vx, vz, sub))
                continue;
            calcularLuz(vx * s, 0.0f, vz * s, 0, 1, 0, 0, 0, luzPiso[vz][vx]);
            calcularLuz(vx * s, PARED, vz * s, 0, -1, 0, 0, 0, luzTecho[vz][vx]);
        }

    glBegin(GL_QUADS);
    for (cz = 0; cz < mapaH; cz++)
        for (cx = 0; cx < mapaW; cx++)
        {
            const float *F = ((cx + cz) & 1) ? A : B;
            if (esPared(cx, cz))
                continue;
            for (j = 0; j < sub; j++)
                for (i = 0; i < sub; i++)
                {
                    int x0 = cx * sub + i, z0 = cz * sub + j;
                    float wx0 = x0 * s, wz0 = z0 * s, wx1 = wx0 + s, wz1 = wz0 + s;
                    colorIluminado(F[0], F[1], F[2], luzPiso[z0][x0]);
                    glVertex3f(wx0, 0, wz0);
                    colorIluminado(F[0], F[1], F[2], luzPiso[z0][x0 + 1]);
                    glVertex3f(wx1, 0, wz0);
                    colorIluminado(F[0], F[1], F[2], luzPiso[z0 + 1][x0 + 1]);
                    glVertex3f(wx1, 0, wz1);
                    colorIluminado(F[0], F[1], F[2], luzPiso[z0 + 1][x0]);
                    glVertex3f(wx0, 0, wz1);

                    colorIluminado(T[0], T[1], T[2], luzTecho[z0][x0]);
                    glVertex3f(wx0, PARED, wz0);
                    colorIluminado(T[0], T[1], T[2], luzTecho[z0 + 1][x0]);
                    glVertex3f(wx0, PARED, wz1);
                    colorIluminado(T[0], T[1], T[2], luzTecho[z0 + 1][x0 + 1]);
                    glVertex3f(wx1, PARED, wz1);
                    colorIluminado(T[0], T[1], T[2], luzTecho[z0][x0 + 1]);
                    glVertex3f(wx1, PARED, wz0);
                }
        }
    glEnd();
}

void dibujarporsegmentos(float ax, float az, float bx, float bz, int r, int g, int b)
{
    float luz[MAX_SUB + 1][FILAS_PARED + 1][3];
    float len = sqrtf((bx - ax) * (bx - ax) + (bz - az) * (bz - az));
    float nx = -(bz - az) / len, nz = (bx - ax) / len;
    int segs = nivel->subdivision, filas = nivel->subdivision * 2, s, row;
    float rowH = PARED / filas;

    for (s = 0; s <= segs; s++)
        for (row = 0; row <= filas; row++)
        {
            float t = (float)s / segs;
            calcularLuz(ax + (bx - ax) * t, row * rowH, az + (bz - az) * t, nx, 0, nz, nx * 0.03f, nz * 0.03f, luz[s][row]);
        }

    glBegin(GL_QUADS);
    for (s = 0; s < segs; s++)
    {
        float t0 = (float)s / segs, t1 = (float)(s + 1) / segs;
        float x0 = ax + (bx - ax) * t0, z0 = az + (bz - az) * t0;
        float x1 = ax + (bx - ax) * t1, z1 = az + (bz - az) * t1;
        for (row = 0; row < filas; row++)
        {
            float y0 = row * rowH, y1 = y0 + rowH;
            float k = row < filas / 4 ? 0.62f : (((s + row / 2) & 1) ? 1.0f : 0.9f);
            float cr = r / 255.0f * k, cg = g / 255.0f * k, cb = b / 255.0f * k;
            colorIluminado(cr, cg, cb, luz[s][row]);
            glVertex3f(x0, y0, z0);
            colorIluminado(cr, cg, cb, luz[s + 1][row]);
            glVertex3f(x1, y0, z1);
            colorIluminado(cr, cg, cb, luz[s + 1][row + 1]);
            glVertex3f(x1, y1, z1);
            colorIluminado(cr, cg, cb, luz[s][row + 1]);
            glVertex3f(x0, y1, z0);
        }
    }
    glEnd();
}

void dibujarDigito(float cx, float cy, float cz, float rx, float rz, float tam, int d)
{
    static const unsigned char mascara[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
    static const float seg[7][4] = {
        {-0.3f, 0.42f, 0.3f, 0.5f},
        {0.22f, 0.0f, 0.3f, 0.5f},
        {0.22f, -0.5f, 0.3f, 0.0f},
        {-0.3f, -0.5f, 0.3f, -0.42f},
        {-0.3f, -0.5f, -0.22f, 0.0f},
        {-0.3f, 0.0f, -0.22f, 0.5f},
        {-0.3f, -0.04f, 0.3f, 0.04f}};
    int i;
    glBegin(GL_QUADS);
    for (i = 0; i < 7; i++)
    {
        float u0 = seg[i][0] * tam, v0 = seg[i][1] * tam, u1 = seg[i][2] * tam, v1 = seg[i][3] * tam;
        if (!(mascara[d % 10] >> i & 1))
            continue;
        glVertex3f(cx + rx * u0, cy + v0, cz + rz * u0);
        glVertex3f(cx + rx * u1, cy + v0, cz + rz * u1);
        glVertex3f(cx + rx * u1, cy + v1, cz + rz * u1);
        glVertex3f(cx + rx * u0, cy + v1, cz + rz * u0);
    }
    glEnd();
}

static void dibujarPanelPuerta(float ax, float az, float bx, float bz, char c)
{
    float col[3], brillo, ux = (bx - ax) / CELDA, uz = (bz - az) / CELDA;
    float nx = -uz, nz = ux, ox = nx * 0.02f, oz = nz * 0.02f;
    int estado = estadoPuerta(c), f;
    colorPuerta(c, col);
    brillo = estado == 1 ? 0.75f + 0.25f * sinf(tiempoJuego * 4.0f) : 0.45f;
    glBegin(GL_QUADS);
    for (f = 0; f < 6; f++)
    {
        float y0 = 0.1f + f * 0.55f, y1 = y0 + 0.42f;
        float k = brillo * ((f & 1) ? 0.8f : 1.0f);
        glColor3f(col[0] * k, col[1] * k, col[2] * k);
        glVertex3f(ax + ux * 0.35f + ox, y0, az + uz * 0.35f + oz);
        glVertex3f(ax + ux * 1.65f + ox, y0, az + uz * 1.65f + oz);
        glVertex3f(ax + ux * 1.65f + ox, y1, az + uz * 1.65f + oz);
        glVertex3f(ax + ux * 0.35f + ox, y1, az + uz * 0.35f + oz);
    }
    glEnd();
    if (c >= '1' && c <= '4')
    {
        glColor3f(1, 1, 1);
        dibujarDigito(ax + ux + ox * 2, 3.55f, az + uz + oz * 2, ux, uz, 0.6f, c - '0');
    }
}

static void dibujarRejas(float ax, float az, float bx, float bz)
{
    float ux = (bx - ax) / CELDA, uz = (bz - az) / CELDA, nx = -uz, nz = ux;
    float luz[3];
    int i;
    dibujarporsegmentos(ax, az, bx, bz, 30, 30, 34);
    luzEn((ax + bx) / 2, 1.5f, (az + bz) / 2, nx, 0, nz, nx * 0.05f, nz * 0.05f, luz);
    colorIluminado(0.55f, 0.55f, 0.6f, luz);
    glBegin(GL_QUADS);
    for (i = 0; i < 9; i++)
    {
        float t0 = 0.12f + i * 0.2f, t1 = t0 + 0.07f;
        glVertex3f(ax + ux * t0 + nx * 0.03f, 0, az + uz * t0 + nz * 0.03f);
        glVertex3f(ax + ux * t1 + nx * 0.03f, 0, az + uz * t1 + nz * 0.03f);
        glVertex3f(ax + ux * t1 + nx * 0.03f, PARED, az + uz * t1 + nz * 0.03f);
        glVertex3f(ax + ux * t0 + nx * 0.03f, PARED, az + uz * t0 + nz * 0.03f);
    }
    for (i = 0; i < 2; i++)
    {
        float y0 = 1.0f + i * 1.6f;
        glVertex3f(ax + nx * 0.04f, y0, az + nz * 0.04f);
        glVertex3f(bx + nx * 0.04f, y0, bz + nz * 0.04f);
        glVertex3f(bx + nx * 0.04f, y0 + 0.1f, bz + nz * 0.04f);
        glVertex3f(ax + nx * 0.04f, y0 + 0.1f, az + nz * 0.04f);
    }
    glEnd();
}

static void caraPared(int cx, int cz, int dx, int dz)
{
    int wx = cx + dx, wz = cz + dz;
    int h = ((wx * 7 + wz * 13) % 3 + 3) % 3;
    char c = celda(wx, wz);
    float x0 = cx * CELDA, z0 = cz * CELDA, x1 = x0 + CELDA, z1 = z0 + CELDA;
    float ax, az, bx, bz;
    const float *p = nivel->pared[h];
    if (dx == 1)
    {
        ax = x1;
        az = z0;
        bx = x1;
        bz = z1;
    }
    else if (dx == -1)
    {
        ax = x0;
        az = z1;
        bx = x0;
        bz = z0;
    }
    else if (dz == 1)
    {
        ax = x1;
        az = z1;
        bx = x0;
        bz = z1;
    }
    else
    {
        ax = x0;
        az = z0;
        bx = x1;
        bz = z0;
    }
    if (esPuerta(c))
    {
        dibujarporsegmentos(ax, az, bx, bz, 90, 90, 96);
        dibujarPanelPuerta(ax, az, bx, bz, c);
    }
    else if (c == 'D')
        dibujarRejas(ax, az, bx, bz);
    else if (nivel->estiloAbierto)
    {
        if (dz == -1)
            dibujarporsegmentos(ax, az, bx, bz, 110, 60, 50);
        else if (dx == 1)
            dibujarporsegmentos(ax, az, bx, bz, 70, 95, 60);
        else if (dz == 1)
            dibujarporsegmentos(ax, az, bx, bz, 90, 90, 100);
        else
            dibujarporsegmentos(ax, az, bx, bz, 120, 100, 60);
    }
    else
        dibujarporsegmentos(ax, az, bx, bz, (int)(p[0] * 255), (int)(p[1] * 255), (int)(p[2] * 255));
}

void dibujarParedes(void)
{
    int cx, cz;
    for (cz = 0; cz < mapaH; cz++)
        for (cx = 0; cx < mapaW; cx++)
        {
            if (esPared(cx, cz))
                continue;
            if (esPared(cx + 1, cz))
                caraPared(cx, cz, 1, 0);
            if (esPared(cx - 1, cz))
                caraPared(cx, cz, -1, 0);
            if (esPared(cx, cz + 1))
                caraPared(cx, cz, 0, 1);
            if (esPared(cx, cz - 1))
                caraPared(cx, cz, 0, -1);
        }
}
