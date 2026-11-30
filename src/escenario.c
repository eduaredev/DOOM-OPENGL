#include "escenario.h"

static void color3(int r, int g, int b)
{
    glColor3ub(r, g, b);
}

void dibujartyp(void)
{
    int n = (int)(ESPACIO * 2 / TECHO);
    glBegin(GL_QUADS);
    for (int i = 0; i < n; i++)
    {
        for (int j = 0; j < n; j++)
        {
            float x0 = -ESPACIO + i * TECHO, x1 = x0 + TECHO;
            float z0 = -ESPACIO + j * TECHO, z1 = z0 + TECHO;
            if ((i + j) & 1)
                color3(48, 48, 56);
            else
                color3(40, 40, 48);
            glVertex3f(x0, 0, z0);
            glVertex3f(x1, 0, z0);
            glVertex3f(x1, 0, z1);
            glVertex3f(x0, 0, z1);

            if ((i + j) & 1)
                color3(48, 48, 56);
            else
                color3(40, 40, 48);
            glVertex3f(x0, PARED, z0);
            glVertex3f(x0, PARED, z1);
            glVertex3f(x1, PARED, z1);
            glVertex3f(x1, PARED, z0);
        }
    }
    glEnd();
}

void dibujarporsegmentos(float ax, float az, float bx, float bz, int r, int g, int b)
{
    float len = sqrtf((bx - ax) * (bx - ax) + (bz - az) * (bz - az));
    int segs = (int)(len / TECHO), row;
    int rows = 3;
    float rowH = PARED / rows;

    glBegin(GL_QUADS);
    for (int s = 0; s < segs; s++)
    {
        float t0 = (float)s / segs, t1 = (float)(s + 1) / segs;
        float x0 = ax + (bx - ax) * t0, z0 = az + (bz - az) * t0;
        float x1 = ax + (bx - ax) * t1, z1 = az + (bz - az) * t1;
        for (row = 0; row < rows; row++)
        {
            float y0 = row * rowH, y1 = y0 + rowH;
            int k = ((s + row) & 1) ? 0 : 18;
            if (row == 0)
                k -= 25;
            color3(r + k < 0 ? 0 : r + k, g + k < 0 ? 0 : g + k, b + k < 0 ? 0 : b + k);
            glVertex3f(x0, y0, z0);
            glVertex3f(x1, y0, z1);
            glVertex3f(x1, y1, z1);
            glVertex3f(x0, y1, z0);
        }
    }
    glEnd();
}

void dibujarParedes(void)
{
    dibujarporsegmentos(-ESPACIO, -ESPACIO, ESPACIO, -ESPACIO, 40, 40, 48);
    dibujarporsegmentos(ESPACIO, -ESPACIO, ESPACIO, ESPACIO, 40, 40, 48);
    dibujarporsegmentos(ESPACIO, ESPACIO, -ESPACIO, ESPACIO, 40, 40, 48);
    dibujarporsegmentos(-ESPACIO, ESPACIO, -ESPACIO, -ESPACIO, 40, 40, 48);
}

void colisionBordes(float *x, float *z, float radio)
{
    float lim = ESPACIO - radio;
    if (*x > lim)
        *x = lim;
    if (*x < -lim)
        *x = -lim;
    if (*z > lim)
        *z = lim;
    if (*z < -lim)
        *z = -lim;
}

float distanciaPared(float x, float z, float dx, float dz)
{
    float tx = 1e9f, tz = 1e9f;
    if (dx > 0)
        tx = (ESPACIO - x) / dx;
    else if (dx < 0)
        tx = (-ESPACIO - x) / dx;
    if (dz > 0)
        tz = (ESPACIO - z) / dz;
    else if (dz < 0)
        tz = (-ESPACIO - z) / dz;
    return tx < tz ? tx : tz;
}
