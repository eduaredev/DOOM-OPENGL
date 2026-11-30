#include "juego.h"
#include "sprite.h"
#include "escenario.h"
#include "arma.h"
#include "enemigos.h"
#include "objetos.h"

int winW = 960, winH = 600;
float px = 0.0f, pz = 8.0f;
float pAngle = 0.0f;
int salud = 100;
float flashDanio = 0.0f;
float tiempoJuego = 0.0f;

static int keys[256];
static int special[256];
static int lastTime = 0;
static float balanceo = 0.0f;
static float cant_balanceo = 0.0f;
static int mouseFire;
static int CapturaMouse = 1;

static void display(void);
static void update(void);
static void keyDown(unsigned char k, int x, int y);
static void keyUp(unsigned char k, int x, int y);
static void specDown(int k, int x, int y);
static void specUp(int k, int x, int y);
static void mouseMove(int x, int y);
static void mouseButton(int button, int state, int x, int y);
static void reshape(int w, int h);
static void reiniciarEscena(void);
static void dibujarHUD(void);

int main(int argc, char **argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(winW, winH);
    glutCreateWindow("DOOM - OpenGL");

    glEnable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glShadeModel(GL_FLAT);

    srand(1234);
    cargarArma();
    cargarEnemigos();
    cargarObjetos();
    reiniciarEscena();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutIdleFunc(update);
    glutKeyboardFunc(keyDown);
    glutKeyboardUpFunc(keyUp);
    glutSpecialFunc(specDown);
    glutSpecialUpFunc(specUp);
    glutPassiveMotionFunc(mouseMove);
    glutMotionFunc(mouseMove);
    glutMouseFunc(mouseButton);
    glutIgnoreKeyRepeat(1);
    glutSetCursor(GLUT_CURSOR_NONE);

    lastTime = glutGet(GLUT_ELAPSED_TIME);
    glutMainLoop();
    return 0;
}

float aleatorio(void)
{
    return (float)rand() / (float)RAND_MAX;
}

static void reiniciarEscena(void)
{
    px = 0.0f;
    pz = 8.0f;
    pAngle = 0.0f;
    salud = 100;
    balas = CARGADOR;
    flashDanio = 0.0f;

    reiniciarEnemigos();
    agregarEnemigo(ET_ZOMBIE, -6.0f, -6.0f);
    agregarEnemigo(ET_ZOMBIE, 6.0f, -8.0f);
    agregarEnemigo(ET_ZOMBIE, 0.0f, -12.0f);
    agregarEnemigo(ET_IMP, -10.0f, -12.0f);
    agregarEnemigo(ET_IMP, 10.0f, -2.0f);

    reiniciarObjetos();
    agregarLampara(LAMPARA_ALTA, -14.0f, -14.0f);
    agregarLampara(LAMPARA_ALTA, 14.0f, -14.0f);
    agregarLampara(LAMPARA_ALTA, -14.0f, 14.0f);
    agregarLampara(LAMPARA_ALTA, 14.0f, 14.0f);
    agregarLampara(LAMPARA_COLUMNA, -14.0f, 0.0f);
    agregarLampara(LAMPARA_COLUMNA, 14.0f, 0.0f);
    agregarBarril(-3.0f, -2.0f);
    agregarBarril(-1.6f, -2.6f);
    agregarBarril(-2.4f, -3.8f);
    agregarBarril(4.0f, -4.0f);
    agregarBarril(8.0f, 6.0f);
}

void danarJugador(int danio)
{
    salud -= danio;
    flashDanio += danio * 0.04f;
    if (flashDanio > 0.8f)
        flashDanio = 0.8f;
}

void ataqueJugador(float alcance, int danio, int golpe)
{
    float dx = sinf(pAngle), dz = -cosf(pAngle);
    float pared = distanciaPared(px, pz, dx, dz);
    float limite = pared < alcance ? pared : alcance;
    int enemigo, barril;
    float tEnemigo = rayoEnemigos(px, pz, dx, dz, limite, &enemigo);
    float tBarril = rayoBarriles(px, pz, dx, dz, limite, &barril);

    if (enemigo >= 0 && (barril < 0 || tEnemigo < tBarril))
    {
        Enemigo *e = obtenerEnemigo(enemigo);
        danarEnemigo(enemigo, danio);
        crearEfecto(EF_SANGRE, e->x - dx * 0.3f, ALTURA_OJO - 0.3f, e->z - dz * 0.3f);
    }
    else if (barril >= 0)
        explotarBarril(barril);
    else if (pared <= alcance)
        crearEfecto(EF_HUMO, px + dx * (pared - 0.05f), ALTURA_OJO, pz + dz * (pared - 0.05f));

    if (!golpe)
        despertarEnemigos(px, pz, 20.0f);
}

static void reshape(int w, int h)
{
    winW = w;
    winH = h > 0 ? h : 1;
    glViewport(0, 0, winW, winH);
}

static void update(void)
{
    int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = (now - lastTime) / 1000.0f, fx, fz, rx, rz, mx = 0, mz = 0, len, tics;
    lastTime = now;
    if (dt > 0.1f)
        dt = 0.1f;
    tiempoJuego += dt;

    if (special[GLUT_KEY_LEFT] || keys['q'])
        pAngle -= VELOCIDAD_GIRO * dt;
    if (special[GLUT_KEY_RIGHT] || keys['e'])
        pAngle += VELOCIDAD_GIRO * dt;
    fx = sinf(pAngle);
    fz = -cosf(pAngle);
    rx = cosf(pAngle);
    rz = sinf(pAngle);
    if (keys['w'] || special[GLUT_KEY_UP])
    {
        mx += fx;
        mz += fz;
    }
    if (keys['s'] || special[GLUT_KEY_DOWN])
    {
        mx -= fx;
        mz -= fz;
    }
    if (keys['d'])
    {
        mx += rx;
        mz += rz;
    }
    if (keys['a'])
    {
        mx -= rx;
        mz -= rz;
    }

    len = sqrtf(mx * mx + mz * mz);
    if (len > 0.001f)
    {
        px += mx / len * VELOCIDAD_MOV * dt;
        pz += mz / len * VELOCIDAD_MOV * dt;
        balanceo += dt * 9.0f;
        cant_balanceo += dt * 4.0f;
        if (cant_balanceo > 1)
            cant_balanceo = 1;
    }
    else
    {
        cant_balanceo -= dt * 4.0f;
        if (cant_balanceo < 0)
            cant_balanceo = 0;
    }

    empujarJugadorEnemigos();
    empujarJugadorObjetos();
    colisionBordes(&px, &pz, RADIO_JUGADOR);

    tics = dt * MOV_VEL_TIC;
    tickWeapon(tics, keys[' '] || mouseFire);
    tickRecarga(dt);
    actualizarEnemigos(tics, dt);
    actualizarObjetos(tics);

    flashDanio -= dt * 1.5f;
    if (flashDanio < 0)
        flashDanio = 0;
    if (salud <= 0)
        reiniciarEscena();

    glutPostRedisplay();
}

static void keyDown(unsigned char k, int x, int y)
{
    (void)x;
    (void)y;
    if (k == 27)
        exit(0);
    if (k >= 'A' && k <= 'Z')
        k = k - 'A' + 'a';
    if (k == 'r')
        iniciarRecarga();
    if (k == '1')
        cambiarArma(ARMA_PISTOLA);
    if (k == '2')
        cambiarArma(ARMA_MANO);
    if (k == 'n')
        reiniciarEscena();
    keys[k] = 1;
}

static void keyUp(unsigned char k, int x, int y)
{
    (void)x;
    (void)y;
    if (k >= 'A' && k <= 'Z')
        k = k - 'A' + 'a';
    keys[k] = 0;
}

static void specDown(int k, int x, int y)
{
    (void)x;
    (void)y;
    if (k < 256)
        special[k] = 1;
}

static void specUp(int k, int x, int y)
{
    (void)x;
    (void)y;
    if (k < 256)
        special[k] = 0;
}

static void mouseMove(int x, int y)
{
    int cx = winW / 2, cy = winH / 2;
    if (!CapturaMouse)
        return;
    if (x == cx && y == cy)
        return;
    pAngle += (x - cx) * SENS_MOUSE;
    glutWarpPointer(cx, cy);
}

static void mouseButton(int button, int state, int x, int y)
{
    (void)x;
    (void)y;
    if (button == GLUT_LEFT_BUTTON)
        mouseFire = (state == GLUT_DOWN);
    if ((button == 3 || button == 4) && state == GLUT_DOWN)
        alternarArma();
}

static void texto(int x, int y, const char *s)
{
    glColor3f(0, 0, 0);
    glRasterPos2i(x + 2, y - 2);
    glutBitmapString(GLUT_BITMAP_HELVETICA_18, (const unsigned char *)s);
    glColor3f(1, 1, 1);
    glRasterPos2i(x, y);
    glutBitmapString(GLUT_BITMAP_HELVETICA_18, (const unsigned char *)s);
}

static void dibujarHUD(void)
{
    char buf[64];
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, winW, 0, winH);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);

    if (flashDanio > 0)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(1, 0, 0, flashDanio);
        glBegin(GL_QUADS);
        glVertex2f(0, 0);
        glVertex2f((float)winW, 0);
        glVertex2f((float)winW, (float)winH);
        glVertex2f(0, (float)winH);
        glEnd();
        glDisable(GL_BLEND);
    }

    snprintf(buf, sizeof buf, "SALUD %d%%", salud);
    texto(20, 20, buf);
    if (armaActual == ARMA_PISTOLA)
        snprintf(buf, sizeof buf, "[1] PISTOLA  %d/%d", balas, CARGADOR);
    else
        snprintf(buf, sizeof buf, "[2] MANO");
    texto(winW - 230, 20, buf);
    snprintf(buf, sizeof buf, "ENEMIGOS %d", enemigosVivos());
    texto(20, winH - 30, buf);

    glEnable(GL_DEPTH_TEST);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

static void display(void)
{
    float lx = sinf(pAngle), lz = -cosf(pAngle);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(65.0, (double)winW / winH, 0.05, 100.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gluLookAt(px, ALTURA_OJO, pz, px + lx, ALTURA_OJO, pz + lz, 0, 1, 0);

    dibujartyp();
    dibujarParedes();

    glEnable(GL_TEXTURE_2D);
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, 0.5f);
    dibujarObjetos();
    dibujarEnemigos();
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_TEXTURE_2D);

    dibujarArma(balanceo, cant_balanceo);
    dibujarHUD();
    glutSwapBuffers();
}
