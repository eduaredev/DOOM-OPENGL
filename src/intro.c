#include "intro.h"
#include "hud.h"

#define NUM_ESTRELLAS 400
#define VW 1000.0f
#define VH 600.0f

typedef struct
{
    float x, y, z;
} Estrella;

typedef struct
{
    float inicio, fin;
    const char *texto;
    float r, g, b;
    int y;
} Subtitulo;

static Estrella estrellas[NUM_ESTRELLAS];
static float t;
static const Subtitulo subtitulos[] = {
    {1.0f, 7.6f, "AÑO 2077", 1.0f, 0.85f, 0.4f, 120},
    {2.6f, 7.6f, "La estación minera dejó de transmitir hace 13 días.", 0.9f, 0.9f, 0.9f, 90},
    {9.0f, 15.6f, "Su último mensaje fue una sola frase:", 0.9f, 0.9f, 0.9f, 120},
    {11.4f, 15.6f, "\"Algo despertó bajo el hielo.\"", 1.0f, 0.35f, 0.3f, 90},
    {17.0f, 23.6f, "Te enviaron solo. Sin refuerzos. Sin regreso.", 0.9f, 0.9f, 0.9f, 120},
    {19.8f, 23.6f, "Una nave. Un arma. Cuatro salas selladas.", 0.9f, 0.9f, 0.9f, 90},
    {27.0f, 30.0f, "Estación  -  Luna Endor", 0.8f, 0.8f, 0.85f, 200}};

static float azar(unsigned *s);
void iniciarIntro(void);
int actualizarIntro(float dt);
void saltarIntro(void);
static float suave(float a, float b, float x);
static void circulo(float cx, float cy, float r, float cr, float cg, float cb, float br, float bg, float bb);
static void dibujarEstrellas(float estiramiento);
static void dibujarNave(float x, float y, float escala, float brillo);
static void dibujarEstacion(float x, float y, float escala);
static void escenaPlaneta(float k);
static void escenaEstacion(float k);
static void escenaAtraque(float k);
static void titulo(float alfa);
static void maquinaEscribir(const Subtitulo *s);
void dibujarIntro(void);

static float azar(unsigned *s)
{
    *s = *s * 1664525u + 1013904223u;
    return (float)(*s >> 8) / 16777216.0f;
}

void iniciarIntro(void)
{
    unsigned s = 77;
    int i;
    t = 0;
    for (i = 0; i < NUM_ESTRELLAS; i++)
    {
        estrellas[i].x = (azar(&s) - 0.5f) * 2.0f;
        estrellas[i].y = (azar(&s) - 0.5f) * 2.0f;
        estrellas[i].z = 0.05f + azar(&s);
    }
}

int actualizarIntro(float dt)
{
    int i;
    float velocidad = t < 8.0f ? 0.9f : (t < 24.0f ? 0.06f : 0.25f);
    t += dt;
    for (i = 0; i < NUM_ESTRELLAS; i++)
    {
        estrellas[i].z -= velocidad * dt;
        if (estrellas[i].z <= 0.02f)
            estrellas[i].z += 1.0f;
    }
    return t >= DURACION_INTRO;
}

void saltarIntro(void)
{
    t = DURACION_INTRO;
}

static float suave(float a, float b, float x)
{
    float k = (x - a) / (b - a);
    if (k < 0)
        k = 0;
    if (k > 1)
        k = 1;
    return k * k * (3 - 2 * k);
}

static void circulo(float cx, float cy, float r, float cr, float cg, float cb, float br, float bg, float bb)
{
    int i;
    glBegin(GL_TRIANGLE_FAN);
    glColor3f(cr, cg, cb);
    glVertex2f(cx - r * 0.35f, cy + r * 0.35f);
    for (i = 0; i <= 48; i++)
    {
        float a = i / 48.0f * 2 * PI;
        float luz = 0.5f + 0.5f * cosf(a - 2.3f);
        glColor3f(br + (cr - br) * luz, bg + (cg - bg) * luz, bb + (cb - bb) * luz);
        glVertex2f(cx + cosf(a) * r, cy + sinf(a) * r);
    }
    glEnd();
}

static void dibujarEstrellas(float estiramiento)
{
    int i;
    glBegin(GL_LINES);
    for (i = 0; i < NUM_ESTRELLAS; i++)
    {
        Estrella *e = &estrellas[i];
        float sx = VW / 2 + e->x / e->z * 120.0f, sy = VH / 2 + e->y / e->z * 120.0f;
        float z2 = e->z + estiramiento, sx2 = VW / 2 + e->x / z2 * 120.0f, sy2 = VH / 2 + e->y / z2 * 120.0f;
        float b = 1.0f - e->z;
        glColor3f(b, b, b * 1.1f);
        glVertex2f(sx, sy);
        glColor3f(b * 0.2f, b * 0.2f, b * 0.3f);
        glVertex2f(sx2 + 0.8f, sy2 + 0.8f);
    }
    glEnd();
}

static void dibujarNave(float x, float y, float escala, float brillo)
{
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(escala, escala, 1);
    glBegin(GL_TRIANGLES);
    glColor3f(0.55f, 0.58f, 0.62f);
    glVertex2f(40, 0);
    glVertex2f(-30, 12);
    glVertex2f(-30, -12);
    glColor3f(0.35f, 0.37f, 0.42f);
    glVertex2f(-10, 0);
    glVertex2f(-34, 30);
    glVertex2f(-26, 0);
    glVertex2f(-10, 0);
    glVertex2f(-34, -30);
    glVertex2f(-26, 0);
    glEnd();
    glColor3f(0.3f, 0.8f, 1.0f);
    glBegin(GL_QUADS);
    glVertex2f(12, 3);
    glVertex2f(24, 2);
    glVertex2f(24, -2);
    glVertex2f(12, -3);
    glEnd();
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glBegin(GL_TRIANGLES);
    glColor4f(1.0f, 0.6f, 0.2f, 0.9f * brillo);
    glVertex2f(-30, 7);
    glVertex2f(-30, -7);
    glColor4f(1.0f, 0.3f, 0.1f, 0.0f);
    glVertex2f(-70 - 15 * sinf(t * 40), 0);
    glEnd();
    glDisable(GL_BLEND);
    glPopMatrix();
}

static void dibujarEstacion(float x, float y, float escala)
{
    float giro = t * 8.0f;
    int i;
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(escala, escala, 1);
    glColor3f(0.2f, 0.25f, 0.45f);
    glBegin(GL_QUADS);
    glVertex2f(-120, 6);
    glVertex2f(-40, 6);
    glVertex2f(-40, -6);
    glVertex2f(-120, -6);
    glVertex2f(40, 6);
    glVertex2f(120, 6);
    glVertex2f(120, -6);
    glVertex2f(40, -6);
    glEnd();
    glColor3f(0.15f, 0.2f, 0.35f);
    glBegin(GL_LINES);
    for (i = -120; i <= 120; i += 10)
        if (i < -40 || i > 40)
        {
            glVertex2f((float)i, 6);
            glVertex2f((float)i, -6);
        }
    glEnd();
    glPushMatrix();
    glRotatef(giro, 0, 0, 1);
    glLineWidth(6);
    glColor3f(0.45f, 0.47f, 0.5f);
    glBegin(GL_LINE_LOOP);
    for (i = 0; i < 40; i++)
        glVertex2f(cosf(i / 40.0f * 2 * PI) * 42, sinf(i / 40.0f * 2 * PI) * 42);
    glEnd();
    glLineWidth(3);
    glBegin(GL_LINES);
    for (i = 0; i < 4; i++)
    {
        glVertex2f(0, 0);
        glVertex2f(cosf(i * PI / 2) * 42, sinf(i * PI / 2) * 42);
    }
    glEnd();
    glLineWidth(1);
    glPopMatrix();
    circulo(0, 0, 16, 0.6f, 0.62f, 0.66f, 0.25f, 0.26f, 0.3f);
    for (i = 0; i < 4; i++)
    {
        float on = sinf(t * 6.0f + i * 1.7f) > 0.2f;
        float a = i * PI / 2 + PI / 4;
        glPointSize(6);
        glBegin(GL_POINTS);
        glColor3f(on ? 1.0f : 0.3f, on ? 0.1f : 0.05f, 0.05f);
        glVertex2f(cosf(a) * 20, sinf(a) * 20);
        glEnd();
    }
    glPointSize(1);
    glPopMatrix();
}

static void escenaPlaneta(float k)
{
    circulo(680, 260, 210, 0.75f, 0.82f, 0.95f, 0.08f, 0.1f, 0.18f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.5f, 0.6f, 0.8f, 0.25f);
    glBegin(GL_QUADS);
    glVertex2f(480, 300);
    glVertex2f(880, 330);
    glVertex2f(880, 315);
    glVertex2f(480, 285);
    glVertex2f(490, 210);
    glVertex2f(870, 240);
    glVertex2f(870, 228);
    glVertex2f(490, 198);
    glEnd();
    glDisable(GL_BLEND);
    circulo(330, 430, 36, 0.8f, 0.78f, 0.75f, 0.15f, 0.14f, 0.14f);
    dibujarEstacion(372, 452, 0.12f);
    dibujarNave(-80 + k * 1200, 160 + k * 120, 0.9f, 1.0f);
}

static void escenaEstacion(float k)
{
    float esc = 0.6f + k * 1.6f;
    circulo(820, 120, 260, 0.75f, 0.82f, 0.95f, 0.08f, 0.1f, 0.18f);
    dibujarEstacion(VW / 2, VH / 2 + 20, esc);
    dibujarNave(VW / 2 - 260 + k * 160, 120 + k * 60, 1.6f - k * 0.5f, 1.0f);
}

static void escenaAtraque(float k)
{
    float esc = 2.2f + k * k * 10.0f;
    dibujarEstacion(VW / 2, VH / 2 + 20, esc);
    glColor3f(0.05f, 0.05f, 0.07f);
    glBegin(GL_QUADS);
    glVertex2f(VW / 2 - 6 * esc, VH / 2 + 20 + 9 * esc);
    glVertex2f(VW / 2 + 6 * esc, VH / 2 + 20 + 9 * esc);
    glVertex2f(VW / 2 + 6 * esc, VH / 2 + 20 - 9 * esc);
    glVertex2f(VW / 2 - 6 * esc, VH / 2 + 20 - 9 * esc);
    glEnd();
}

static void titulo(float alfa)
{
    const char *s = "DOOM OPENGL";
    float ancho = 0;
    const char *c;
    for (c = s; *c; c++)
        ancho += glutStrokeWidth(GLUT_STROKE_ROMAN, *c);
    glPushMatrix();
    glTranslatef(winW / 2.0f - ancho * 0.45f / 2, winH / 2.0f, 0);
    glScalef(0.45f, 0.45f, 1);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glLineWidth(6);
    glColor4f(0.8f, 0.1f, 0.05f, alfa);
    for (c = s; *c; c++)
        glutStrokeCharacter(GLUT_STROKE_ROMAN, *c);
    glLineWidth(1);
    glDisable(GL_BLEND);
    glPopMatrix();
}

static void maquinaEscribir(const Subtitulo *s)
{
    char buf[128];
    int n, len;
    float a;
    if (t < s->inicio || t > s->fin)
        return;
    len = (int)strlen(s->texto);
    n = (int)((t - s->inicio) * 28.0f);
    if (n > len)
        n = len;
    while (n < len && n > 0 && ((unsigned char)s->texto[n] & 0xC0) == 0x80)
        n++;
    memcpy(buf, s->texto, n);
    buf[n] = 0;
    a = 1.0f - suave(s->fin - 0.5f, s->fin, t);
    textoColor((winW - anchoTexto(s->texto, GLUT_BITMAP_HELVETICA_18)) / 2, s->y, buf, GLUT_BITMAP_HELVETICA_18, s->r * a, s->g * a, s->b * a);
}

void dibujarIntro(void)
{
    int i;
    float negro;
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, VW, 0, VH);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_FOG);

    dibujarEstrellas(t < 8.0f ? 0.06f + 0.1f * suave(0, 3, t) : 0.004f);
    if (t >= 8.0f && t < 16.0f)
        escenaPlaneta((t - 8.0f) / 8.0f);
    else if (t >= 16.0f && t < 24.0f)
        escenaEstacion((t - 16.0f) / 8.0f);
    else if (t >= 24.0f && t < 26.5f)
        escenaAtraque((t - 24.0f) / 2.5f);

    iniciar2D();
    negro = 1.0f - suave(0.0f, 1.2f, t);
    for (i = 1; i <= 3; i++)
    {
        float b = i * 8.0f;
        float d = fabsf(t - b);
        if (d < 0.45f)
            negro = fmaxf(negro, 1.0f - d / 0.45f);
    }
    capa(0, 0, 0, negro);
    if (t >= 26.5f)
        capa(0, 0, 0, 1.0f);
    if (t >= 26.2f && t < 27.4f)
        capa(1, 1, 1, t < 26.5f ? suave(26.2f, 26.5f, t) : 1.0f - suave(26.5f, 27.4f, t));
    if (t >= 26.5f)
        titulo(suave(27.0f, 28.2f, t) * (1.0f - suave(29.4f, 30.0f, t)));
    if (t > 0.8f && t < 24.0f)
    {
        float a = suave(0.8f, 1.4f, t) * (1.0f - suave(23.4f, 24.0f, t)) * 0.6f;
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(0, 0, 0, a);
        glBegin(GL_QUADS);
        glVertex2f(0, 66);
        glVertex2f((float)winW, 66);
        glVertex2f((float)winW, 148);
        glVertex2f(0, 148);
        glEnd();
        glDisable(GL_BLEND);
    }
    for (i = 0; i < (int)(sizeof subtitulos / sizeof subtitulos[0]); i++)
        maquinaEscribir(&subtitulos[i]);
    textoColor(winW - 150, 20, "[ENTER] Saltar", GLUT_BITMAP_HELVETICA_12, 0.5f, 0.5f, 0.5f);
    terminar2D();
}
