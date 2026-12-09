#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "sprite.h"
#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif

static int readGrab(const char *path, int *ox, int *oy);
static int existeArchivo(const char *path);
static Sprite cargarRuta(const char *path, int defOx, int defOy, int centrado);
Sprite loadSprite(const char *name, int defOx, int defOy);
Sprite loadSpriteMundo(const char *name);
void cargarRotaciones(const char *prefijo, char cuadro, Sprite out[8]);
void drawPSprite(const Sprite *s, float sx, float sy);
void drawBillboard(const Sprite *s, float x, float y, float z, float escala);

static int readGrab(const char *path, int *ox, int *oy)
{
    unsigned char buf[8];
    FILE *f = fopen(path, "rb");
    if (!f)
        return 0;
    fseek(f, 8, SEEK_SET);
    while (fread(buf, 1, 8, f) == 8)
    {
        unsigned len = (unsigned)buf[0] << 24 | buf[1] << 16 | buf[2] << 8 | buf[3];
        if (memcmp(buf + 4, "grAb", 4) == 0 && len == 8)
        {
            unsigned char d[8];
            if (fread(d, 1, 8, f) != 8)
                break;
            *ox = (int)((unsigned)d[0] << 24 | d[1] << 16 | d[2] << 8 | d[3]);
            *oy = (int)((unsigned)d[4] << 24 | d[5] << 16 | d[6] << 8 | d[7]);
            fclose(f);
            return 1;
        }
        if (memcmp(buf + 4, "IDAT", 4) == 0)
            break;
        fseek(f, (long)len + 4, SEEK_CUR);
    }
    fclose(f);
    return 0;
}

static int existeArchivo(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return 0;
    fclose(f);
    return 1;
}

static Sprite cargarRuta(const char *path, int defOx, int defOy, int centrado)
{
    Sprite s;
    int n;
    unsigned char *img;

    memset(&s, 0, sizeof s);
    img = stbi_load(path, &s.w, &s.h, &n, 4);
    if (!img)
    {
        fprintf(stderr, "No encontre %s\n", path);
        return s;
    }

    s.ox = centrado ? s.w / 2 : defOx;
    s.oy = centrado ? s.h : defOy;
    readGrab(path, &s.ox, &s.oy);

    glGenTextures(1, &s.tex);
    glBindTexture(GL_TEXTURE_2D, s.tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, s.w, s.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, img);
    stbi_image_free(img);
    s.ok = 1;
    return s;
}

Sprite loadSprite(const char *name, int defOx, int defOy)
{
    char path[256];
    snprintf(path, sizeof path, "assets/%s.png", name);
    return cargarRuta(path, defOx, defOy, 0);
}

Sprite loadSpriteMundo(const char *name)
{
    char path[256];
    snprintf(path, sizeof path, "assets/%s.png", name);
    return cargarRuta(path, 0, 0, 1);
}

void cargarRotaciones(const char *prefijo, char cuadro, Sprite out[8])
{
    char path[256];
    int r;
    for (r = 1; r <= 8; r++)
    {
        snprintf(path, sizeof path, "assets/%s%c%d.png", prefijo, cuadro, r);
        if (existeArchivo(path))
        {
            out[r - 1] = cargarRuta(path, 0, 0, 1);
            continue;
        }
        if (r >= 2 && r <= 4)
        {
            snprintf(path, sizeof path, "assets/%s%c%d%c%d.png", prefijo, cuadro, r, cuadro, 10 - r);
            out[r - 1] = cargarRuta(path, 0, 0, 1);
        }
        else
        {
            snprintf(path, sizeof path, "assets/%s%c%d%c%d.png", prefijo, cuadro, 10 - r, cuadro, r);
            out[r - 1] = cargarRuta(path, 0, 0, 1);
            out[r - 1].espejo = 1;
        }
    }
}

void drawPSprite(const Sprite *s, float sx, float sy)
{
    float x = sx - s->ox, y = sy - s->oy;
    if (!s->ok)
        return;
    glBindTexture(GL_TEXTURE_2D, s->tex);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0);
    glVertex2f(x, y);
    glTexCoord2f(1, 0);
    glVertex2f(x + s->w, y);
    glTexCoord2f(1, 1);
    glVertex2f(x + s->w, y + s->h);
    glTexCoord2f(0, 1);
    glVertex2f(x, y + s->h);
    glEnd();
}

void drawBillboard(const Sprite *s, float x, float y, float z, float escala)
{
    float rx = cosf(pAngle), rz = sinf(pAngle);
    float ox = s->espejo ? (float)(s->w - s->ox) : (float)s->ox;
    float l = -ox * DU * escala, r = (s->w - ox) * DU * escala;
    float top = y + s->oy * DU * escala, bot = y + (s->oy - s->h) * DU * escala;
    float u0 = s->espejo ? 1.0f : 0.0f, u1 = 1.0f - u0;
    if (!s->ok)
        return;
    glBindTexture(GL_TEXTURE_2D, s->tex);
    glBegin(GL_QUADS);
    glTexCoord2f(u0, 1);
    glVertex3f(x + rx * l, bot, z + rz * l);
    glTexCoord2f(u1, 1);
    glVertex3f(x + rx * r, bot, z + rz * r);
    glTexCoord2f(u1, 0);
    glVertex3f(x + rx * r, top, z + rz * r);
    glTexCoord2f(u0, 0);
    glVertex3f(x + rx * l, top, z + rz * l);
    glEnd();
}
