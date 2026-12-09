#include "tienda.h"
#include "sprite.h"
#include "hud.h"

typedef struct
{
    const char *nombre;
    const char *descripcion;
    int precio;
} Producto;

static const Producto productos[NUM_OBJETOS] = {
    {"METRALLETA", "Dispara sin parar mientras mantengas el gatillo. [3]", 130},
    {"INVISIBILIDAD", "Los enemigos no te ven durante 1 minuto. [V]", 120},
    {"ARMADURA DE PLASMA", "Todo el daño que recibes se reduce a la mitad.", 100},
    {"CURACIÓN", "Recupera 40 de salud. Puedes comprarla varias veces.", 25}};
static int comprado[NUM_OBJETOS];
static int abierta;
static float abiertaX, abiertaZ;
static Sprite iconos[NUM_OBJETOS];

void cargarTienda(void);
void reiniciarTienda(void);
void abrirTienda(void);
void cerrarTienda(void);
int tiendaAbierta(void);
void actualizarTienda(void);
int tieneObjeto(int i);
int comprarObjeto(int i);
static void icono2D(const Sprite *s, float cx, float cy, float escala);
static void caja2D(float x0, float y0, float x1, float y1, float r, float g, float b, float a);
void dibujarTienda(void);
void dibujarMostrador3D(float x, float z);

void cargarTienda(void)
{
    iconos[OBJ_METRALLETA] = loadSpriteMundo("mguna0");
    iconos[OBJ_INVISIBILIDAD] = loadSpriteMundo("pinsa0");
    iconos[OBJ_ARMADURA] = loadSpriteMundo("arm2a0");
    iconos[OBJ_CURACION] = loadSpriteMundo("media0");
}

void reiniciarTienda(void)
{
    int i;
    for (i = 0; i < NUM_OBJETOS; i++)
        comprado[i] = 0;
    abierta = 0;
}

void abrirTienda(void)
{
    abierta = 1;
    abiertaX = px;
    abiertaZ = pz;
}

void cerrarTienda(void)
{
    abierta = 0;
}

int tiendaAbierta(void)
{
    return abierta;
}

void actualizarTienda(void)
{
    if (abierta && hypotf(px - abiertaX, pz - abiertaZ) > 2.5f)
        abierta = 0;
}

int tieneObjeto(int i)
{
    return comprado[i];
}

int comprarObjeto(int i)
{
    char buf[96];
    if (!abierta || i < 0 || i >= NUM_OBJETOS)
        return 0;
    if (i == OBJ_CURACION && salud >= 100)
    {
        mostrarMensaje("Tu salud ya está completa");
        return 0;
    }
    if (comprado[i] && i != OBJ_CURACION)
    {
        mostrarMensaje("Ya compraste ese objeto");
        return 0;
    }
    if (monedas < productos[i].precio)
    {
        snprintf(buf, sizeof buf, "No te alcanza: necesitas %d monedas y tienes %d", productos[i].precio, monedas);
        mostrarMensaje(buf);
        return 0;
    }
    monedas -= productos[i].precio;
    if (i == OBJ_CURACION)
    {
        salud += CURACION_SALUD;
        if (salud > 100)
            salud = 100;
        snprintf(buf, sizeof buf, "Te curaste: salud %d%%", salud);
        mostrarMensaje(buf);
        return 1;
    }
    comprado[i] = 1;
    snprintf(buf, sizeof buf, "Compraste: %s", productos[i].nombre);
    mostrarMensaje(buf);
    return 1;
}

static void icono2D(const Sprite *s, float cx, float cy, float escala)
{
    float w = s->w * escala, h = s->h * escala;
    if (!s->ok)
        return;
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor3f(1, 1, 1);
    glBindTexture(GL_TEXTURE_2D, s->tex);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 1);
    glVertex2f(cx - w / 2, cy - h / 2);
    glTexCoord2f(1, 1);
    glVertex2f(cx + w / 2, cy - h / 2);
    glTexCoord2f(1, 0);
    glVertex2f(cx + w / 2, cy + h / 2);
    glTexCoord2f(0, 0);
    glVertex2f(cx - w / 2, cy + h / 2);
    glEnd();
    glDisable(GL_BLEND);
    glDisable(GL_TEXTURE_2D);
}

static void caja2D(float x0, float y0, float x1, float y1, float r, float g, float b, float a)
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

void dibujarTienda(void)
{
    char buf[96];
    int i;
    float ancho = 920, alto = 440, x0 = (winW - ancho) / 2, y0 = (winH - alto) / 2;
    if (!abierta)
        return;
    iniciar2D();
    caja2D(0, 0, (float)winW, (float)winH, 0, 0, 0, 0.55f);
    caja2D(x0, y0, x0 + ancho, y0 + alto, 0.07f, 0.06f, 0.05f, 0.95f);
    caja2D(x0, y0 + alto - 6, x0 + ancho, y0 + alto, 0.95f, 0.75f, 0.25f, 1);
    textoCentrado((int)(y0 + alto - 40), "TIENDA DE LA ESTACIÓN", GLUT_BITMAP_TIMES_ROMAN_24, 1, 0.8f, 0.3f);
    snprintf(buf, sizeof buf, "Tus monedas: %d   (solo alcanza para un objeto especial: elige bien)", monedas);
    textoCentrado((int)(y0 + alto - 68), buf, GLUT_BITMAP_HELVETICA_18, 0.9f, 0.9f, 0.9f);
    for (i = 0; i < NUM_OBJETOS; i++)
    {
        float cx = x0 + ancho * (i + 0.5f) / NUM_OBJETOS, top = y0 + alto - 100;
        float bx0 = cx - 108, bx1 = cx + 108;
        int alcanza = monedas >= productos[i].precio;
        caja2D(bx0, y0 + 50, bx1, top, comprado[i] ? 0.1f : 0.14f, comprado[i] ? 0.22f : 0.12f, comprado[i] ? 0.1f : 0.1f, 1);
        icono2D(&iconos[i], cx, top - 62, 2.6f);
        textoCentradoEn((int)cx, (int)(top - 135), productos[i].nombre, GLUT_BITMAP_HELVETICA_18, 1, 0.85f, 0.4f);
        textoParrafo((int)cx, (int)(top - 160), productos[i].descripcion, 190);
        snprintf(buf, sizeof buf, "%d monedas", productos[i].precio);
        textoCentradoEn((int)cx, (int)(y0 + 92), buf, GLUT_BITMAP_HELVETICA_18, alcanza ? 0.5f : 1.0f, alcanza ? 1.0f : 0.35f, alcanza ? 0.5f : 0.3f);
        if (comprado[i] && i != OBJ_CURACION)
            snprintf(buf, sizeof buf, "COMPRADO");
        else
            snprintf(buf, sizeof buf, "[%d] Comprar", i + 1);
        textoCentradoEn((int)cx, (int)(y0 + 64), buf, GLUT_BITMAP_HELVETICA_18, 1, 1, 1);
    }
    textoCentrado((int)(y0 + 18), "[1] [2] [3] [4] comprar   -   [ENTER] o aléjate para salir", GLUT_BITMAP_HELVETICA_12, 0.6f, 0.6f, 0.6f);
    terminar2D();
}

void dibujarMostrador3D(float x, float z)
{
    int i;
    float rx = cosf(pAngle), rz = sinf(pAngle);
    glColor3f(1, 1, 1);
    for (i = 0; i < OBJ_CURACION; i++)
    {
        float o = (i - 1) * 0.55f;
        float flota = 1.05f + 0.06f * sinf(tiempoJuego * 2.5f + i * 2.0f);
        if (!comprado[i])
            drawBillboard(&iconos[i], x + rx * o, flota, z + rz * o, 0.7f);
    }
}
