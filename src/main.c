#include "juego.h"
#include "sprite.h"
#include "niveles.h"
#include "escenario.h"
#include "iluminacion.h"
#include "arma.h"
#include "enemigos.h"
#include "objetos.h"
#include "puzzles.h"
#include "hud.h"
#include "intro.h"
#include "tienda.h"
#include "jefe.h"
#define MAX_FOCOS 32
#define MAX_APARICIONES 8
#define MAPA_SEGUNDOS 5.0f
#define MAPA_ESPERA 60.0f
#define DURACION_INVISIBLE 60.0f
#define ESPERA_INVISIBLE 5.0f
#define DURACION_RALENTIZAR 4.0f
#define ESPERA_RALENTIZAR 20.0f
#define ESCALA_RALENTIZAR 0.25f

typedef enum
{
    FOCO_TENUE,
    FOCO_CALIDO
} TipoFoco;

int winW = 960, winH = 600;
float px = 0.0f, pz = 0.0f;
float pAngle = 0.0f;
int salud = 100;
float flashDanio = 0.0f;
float tiempoJuego = 0.0f;
int monedas = MONEDAS_INICIALES;
static int keys[256];
static int special[256];
static int lastTime = 0;
static float balanceo = 0.0f;
static float cant_balanceo = 0.0f;
static int mouseFire;
static int CapturaMouse = 1;
static int enIntro = 1;
static int fuegoPrevio = 0;
static int recompensaPendiente = 0;
static float tiempoMuerte = 0.0f;
static float tiempoInvisible = 0.0f;
static float esperaInvisible = 0.0f;
static float focoX[MAX_FOCOS], focoZ[MAX_FOCOS];
static float aparicionX[MAX_APARICIONES], aparicionZ[MAX_APARICIONES];
static int nApariciones;
static int avisoOscuridad;
static TipoFoco focoTipo[MAX_FOCOS];
static int nFocos;
static char mensaje[128];
static EstadoHUD hud;
static int destinoTransicion = -1;
static float ralentizar = 0.0f;
static float esperaRalentizar = 0.0f;
static float tiempoVictoria = 0.0f;
static int enFinal = 0;
static float delatado = 0.0f;
static int faseTransicion;

int jugadorInvisible(void);
int jugadorOculto(void);
int jugadorEnOscuridadTotal(void);
void enemigoSoltoLlave(int color, float x, float z);
void castigoAltares(void);
static void activarInvisibilidad(void);
static void actualizarInvisibilidad(float dt);
float aleatorio(void);
void mostrarMensaje(const char *m);
void completarSala(const char *m);
static void mirarDireccionLibre(void);
static void aparecerFrentePuerta(char puerta);
static void agregarFoco(TipoFoco tipo, float x, float z);
static void cargarNivel(int n, int desde);
static void iniciarTransicion(int destino);
static void revisarPuertas(void);
void danarJugador(int danio);
void ataqueJugador(float alcance, int danio, int golpe);
void usarMano(void);
static void reshape(int w, int h);
static void abrirMapa(void);
static void actualizarTransicion(float dt);
static void reiniciarProgreso(void);
static void volverAJugar(void);
static void reintentarJefe(void);
static void activarRalentizar(void);
static void actualizarRalentizar(float dt);
static void update(void);
static void keyDown(unsigned char k, int x, int y);
static void keyUp(unsigned char k, int x, int y);
static void specDown(int k, int x, int y);
static void specUp(int k, int x, int y);
static void mouseMove(int x, int y);
static void mouseButton(int button, int state, int x, int y);
static void prepararLuces(void);
static void dibujarFocos(void);
static void display(void);

int main(int argc, char **argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(winW, winH);
    glutCreateWindow("DOOM - OpenGL");

    glEnable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glShadeModel(GL_SMOOTH);

    srand(1234);
    cargarArma();
    cargarEnemigos();
    cargarObjetos();
    cargarPuzzles();
    cargarTienda();
    cargarJefe();
    reiniciarTienda();
    cargarNivel(NIVEL_LOBBY, -1);
    iniciarIntro();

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

int jugadorInvisible(void)
{
    return tiempoInvisible > 0;
}

int jugadorOculto(void)
{
    return jugadorInvisible() || (armaActual == ARMA_LINTERNA && !linternaEncendida()) || jugadorEnOscuridadTotal();
}

int jugadorEnOscuridadTotal(void)
{
    return jefeOscuridad() && !linternaEncendida() && delatado <= 0;
}

void enemigoSoltoLlave(int color, float x, float z)
{
    agregarLlave(color, x, z);
    mostrarMensaje("El guardián soltó una llave");
}

void castigoAltares(void)
{
    int i;
    mostrarMensaje("Los altares rechazan tu ofrenda... ¡los muertos despiertan!");
    flashDanio = 0.4f;
    for (i = 0; i < nApariciones; i++)
    {
        agregarEnemigo(ET_ZOMBIE, aparicionX[i], aparicionZ[i]);
        obtenerEnemigo(enemigosTotales() - 1)->estado = E_PERSEGUIR;
    }
}

static void activarInvisibilidad(void)
{
    char buf[96];
    if (!tieneObjeto(OBJ_INVISIBILIDAD))
        mostrarMensaje("No tienes la invisibilidad. Se vende en la tienda del lobby");
    else if (tiempoInvisible > 0)
        mostrarMensaje("Ya eres invisible");
    else if (esperaInvisible > 0)
    {
        snprintf(buf, sizeof buf, "La invisibilidad se recarga en %d s", (int)ceilf(esperaInvisible));
        mostrarMensaje(buf);
    }
    else
    {
        tiempoInvisible = DURACION_INVISIBLE;
        mostrarMensaje("Eres invisible durante 1 minuto");
    }
}

static void actualizarInvisibilidad(float dt)
{
    if (tiempoInvisible > 0)
    {
        tiempoInvisible -= dt;
        if (tiempoInvisible <= 0)
        {
            tiempoInvisible = 0;
            esperaInvisible = ESPERA_INVISIBLE;
            mostrarMensaje("Vuelves a ser visible");
        }
    }
    else if (esperaInvisible > 0)
        esperaInvisible -= dt;
    hud.invisibleRestante = tiempoInvisible;
    hud.invisibleEspera = esperaInvisible;
}

float aleatorio(void)
{
    return (float)rand() / (float)RAND_MAX;
}

void mostrarMensaje(const char *m)
{
    snprintf(mensaje, sizeof mensaje, "%s", m);
    hud.mensaje = mensaje;
    hud.tiempoMensaje = 3.0f;
}

void completarSala(const char *m)
{
    if (salaTerminada)
        return;
    salaTerminada = 1;
    hud.flashBonus = 0.4f;
    mostrarMensaje(m);
}

static void mirarDireccionLibre(void)
{
    int k;
    float mejor = -1.0f;
    for (k = 0; k < 4; k++)
    {
        float a = k * PI / 2, d = distanciaPared(px, pz, sinf(a), -cosf(a));
        if (d > mejor)
        {
            mejor = d;
            pAngle = a;
        }
    }
}

static void aparecerFrentePuerta(char puerta)
{
    static const int DX[4] = {0, 0, 1, -1}, DZ[4] = {1, -1, 0, 0};
    int x, z, k;
    for (z = 0; z < mapaH; z++)
        for (x = 0; x < mapaW; x++)
            if (mapa[z][x] == puerta)
                for (k = 0; k < 4; k++)
                    if (!esPared(x + DX[k], z + DZ[k]))
                    {
                        px = (x + DX[k] + 0.5f) * CELDA;
                        pz = (z + DZ[k] + 0.5f) * CELDA;
                        pAngle = atan2f((float)DX[k], (float)-DZ[k]);
                    }
}

static void agregarFoco(TipoFoco tipo, float x, float z)
{
    if (nFocos >= MAX_FOCOS)
        return;
    focoTipo[nFocos] = tipo;
    focoX[nFocos] = x;
    focoZ[nFocos] = z;
    nFocos++;
}

static void cargarNivel(int n, int desde)
{
    int x, z, lamparas = 0, barriles = 0;
    copiarMapa(n);
    luzAmbiente = nivel->ambiente;
    reiniciarEnemigos();
    reiniciarObjetos();
    reiniciarPuzzles();
    reiniciarJefe();
    nFocos = 0;
    nApariciones = 0;
    avisoOscuridad = 0;
    flashDanio = 0.0f;
    cerrarTienda();
    salaTerminada = 0;

    for (z = 0; z < mapaH; z++)
        for (x = 0; x < mapaW; x++)
        {
            float wx = (x + 0.5f) * CELDA, wz = (z + 0.5f) * CELDA;
            switch (mapa[z][x])
            {
            case 'P':
                px = wx;
                pz = wz;
                break;
            case 'L':
                agregarLampara(LAMPARA_ALTA, wx, wz);
                lamparas++;
                break;
            case 'C':
                agregarLampara(LAMPARA_COLUMNA, wx, wz);
                break;
            case 'b':
                agregarBarril(wx, wz);
                barriles++;
                break;
            case 'o':
                agregarFoco(FOCO_TENUE, wx, wz);
                break;
            case 'l':
                agregarFoco(FOCO_CALIDO, wx, wz);
                break;
            case 'Z':
                agregarEnemigo(ET_ZOMBIE, wx, wz);
                break;
            case 'I':
                agregarEnemigo(ET_IMP, wx, wz);
                break;
            case 'A':
                agregarEnemigo(ET_ACECHADOR, wx, wz);
                break;
            case 'k':
                agregarInterruptor(wx, wz);
                break;
            case 'T':
                agregarMostrador(wx, wz);
                break;
            case 's':
                agregarBotiquin(BOTIQUIN_CHICO, wx, wz);
                break;
            case 'm':
                agregarBotiquin(BOTIQUIN_GRANDE, wx, wz);
                agregarCuraJefe(wx, wz);
                break;
            case 'B':
                colocarJefe(wx, wz);
                break;
            case 'u':
                agregarLlave(LLAVE_ROJA, wx, wz);
                break;
            case 'v':
                agregarLlave(LLAVE_AZUL, wx, wz);
                break;
            case 'w':
                agregarLlave(LLAVE_AMARILLA, wx, wz);
                break;
            case '?':
                agregarPlaca(wx, wz);
                break;
            case 'p':
                agregarAltar(wx, wz);
                break;
            case 'd':
                agregarPantalla(wx, wz);
                break;
            case 't':
                agregarTrampa(x, z, 0);
                break;
            case 'y':
                agregarTrampa(x, z, 1);
                break;
            case 'G':
                agregarGuardian(wx, wz, LLAVE_AZUL);
                break;
            case 'z':
                if (nApariciones < MAX_APARICIONES)
                {
                    aparicionX[nApariciones] = wx;
                    aparicionZ[nApariciones] = wz;
                    nApariciones++;
                }
                agregarAparicionJefe(wx, wz);
                break;
            }
        }
    fijarCodigo(lamparas % 10, barriles % 10, (lamparas + barriles) % 10);

    mirarDireccionLibre();
    if (n == NIVEL_LOBBY && desde >= 1 && desde <= 4)
        aparecerFrentePuerta((char)('0' + desde));

    forzarLinterna(nivel->linterna);
    activarLuzTactica(nivel->tipo == SALA_JEFE);
    ralentizar = 0;
    esperaRalentizar = 0;
    tiempoVictoria = 0;
    if (nivel->tipo == SALA_JEFE)
    {
        float bx, by, bz, ba;
        posicionJefe(&bx, &by, &bz, &ba);
        pAngle = atan2f(bx - px, -(bz - pz));
        mostrarMensaje("Ataca por la espalda: daño doble. [C] Ralentizar  [F] Luz del arma");
    }
    hud.tiempoIntro = 3.5f;
    hud.mapaVisible = 0;
    if (nivel->linterna)
        mostrarMensaje("Tu pistola no dispara aquí, solo alumbra. Algo te está cazando...");
    if (n == NIVEL_LOBBY && recompensaPendiente)
    {
        char buf[96];
        snprintf(buf, sizeof buf, "+%d monedas por completar la sala (tienes %d)", MONEDAS_POR_SALA, monedas);
        mostrarMensaje(buf);
        recompensaPendiente = 0;
    }
    if (n == NIVEL_LOBBY && desde >= 1 && completado[1] && completado[2] && completado[3] && completado[4] && salud < 100)
    {
        salud = 100;
        mostrarMensaje("Completaste las cuatro salas. Tu salud se restauró al 100%");
        hud.tiempoMensaje = 5.0f;
    }
}

static void iniciarTransicion(int destino)
{
    if (destinoTransicion >= 0)
        return;
    destinoTransicion = destino;
    faseTransicion = 0;
}

static void revisarPuertas(void)
{
    int x, z;
    for (z = 0; z < mapaH; z++)
        for (x = 0; x < mapaW; x++)
        {
            char c = mapa[z][x];
            float qx, qz;
            int estado;
            if (!esPuerta(c))
                continue;
            qx = fmaxf(x * CELDA, fminf(px, (x + 1) * CELDA));
            qz = fmaxf(z * CELDA, fminf(pz, (z + 1) * CELDA));
            if (hypotf(px - qx, pz - qz) > RADIO_JUGADOR + 0.08f)
                continue;
            estado = estadoPuerta(c);
            if (estado == 1)
            {
                if (c == 'X' && !completado[nivelActual])
                {
                    completado[nivelActual] = 1;
                    monedas += MONEDAS_POR_SALA;
                    recompensaPendiente = 1;
                }
                iniciarTransicion(destinoPuerta(c));
            }
            else if (hud.tiempoMensaje <= 0.5f)
            {
                if (estado == 3)
                    mostrarMensaje("La puerta del jefe está sellada. Algo espera detrás...");
                else
                    mostrarMensaje(estado == 2 ? "Ya completaste esta sala" : "Cerrada: completa el objetivo de la sala");
            }
        }
}

void danarJugador(int danio)
{
    if (tieneObjeto(OBJ_ARMADURA))
        danio = (danio + 1) / 2;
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
    float tJefe = rayoJefe(px, pz, dx, dz, limite);

    if (tJefe < limite && (enemigo < 0 || tJefe < tEnemigo) && (barril < 0 || tJefe < tBarril))
    {
        danarJefe(danio);
        crearEfecto(EF_SANGRE, px + dx * (tJefe - 0.1f), ALTURA_OJO, pz + dz * (tJefe - 0.1f));
    }
    else if (enemigo >= 0 && (barril < 0 || tEnemigo < tBarril))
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
    {
        despertarEnemigos(px, pz, 20.0f);
        delatado = 1.5f;
    }
}

void usarMano(void)
{
    if (interactuarMano())
        return;
    ataqueJugador(2.0f, (rand() % 10 + 1) * 2, 1);
}

static void reshape(int w, int h)
{
    winW = w;
    winH = h > 0 ? h : 1;
    glViewport(0, 0, winW, winH);
}

static void abrirMapa(void)
{
    char buf[96];
    if (!nivel->permiteMapa)
        mostrarMensaje("Aquí no hay mapa. Estás solo en la oscuridad");
    else if (hud.mapaEspera > 0)
    {
        snprintf(buf, sizeof buf, "El mapa estará disponible en %d segundos", (int)ceilf(hud.mapaEspera));
        mostrarMensaje(buf);
    }
    else
    {
        hud.mapaVisible = MAPA_SEGUNDOS;
        hud.mapaEspera = MAPA_ESPERA;
    }
}

static void actualizarTransicion(float dt)
{
    if (destinoTransicion < 0)
        return;
    if (faseTransicion == 0)
    {
        hud.fundido += dt * 3.0f;
        if (hud.fundido >= 1.0f)
        {
            hud.fundido = 1.0f;
            cargarNivel(destinoTransicion, nivelActual);
            faseTransicion = 1;
        }
    }
    else
    {
        hud.fundido -= dt * 3.0f;
        if (hud.fundido <= 0.0f)
        {
            hud.fundido = 0.0f;
            destinoTransicion = -1;
        }
    }
}

static void reiniciarProgreso(void)
{
    memset(completado, 0, sizeof completado);
    monedas = MONEDAS_INICIALES;
    reiniciarTienda();
    reiniciarArmas();
    salud = 100;
    tiempoInvisible = 0;
    esperaInvisible = 0;
    hud.mapaEspera = 0;
    recompensaPendiente = 0;
    destinoTransicion = -1;
    hud.fundido = 1.0f;
    faseTransicion = 1;
    destinoTransicion = NIVEL_LOBBY;
    cargarNivel(NIVEL_LOBBY, -1);
    mostrarMensaje("Moriste. Todo el progreso se reinició");
}

static void volverAJugar(void)
{
    tiempoVictoria = 0;
    hud.tiempoVictoria = 0;
    reiniciarProgreso();
    destinoTransicion = -1;
    hud.fundido = 0;
    hud.tiempoMensaje = 0;
    enIntro = 1;
    iniciarIntro();
}

static void reintentarJefe(void)
{
    salud = 100;
    tiempoInvisible = 0;
    esperaInvisible = 0;
    hud.fundido = 1.0f;
    faseTransicion = 1;
    destinoTransicion = NIVEL_JEFE;
    cargarNivel(NIVEL_JEFE, NIVEL_JEFE);
    mostrarMensaje("Reintentas la pelea. ¡Ataca por la espalda!");
}

static void activarRalentizar(void)
{
    char buf[96];
    if (nivel->tipo != SALA_JEFE)
        mostrarMensaje("Ralentizar solo funciona en la sala del jefe");
    else if (ralentizar > 0)
        return;
    else if (esperaRalentizar > 0)
    {
        snprintf(buf, sizeof buf, "Ralentizar se recarga en %d s", (int)ceilf(esperaRalentizar));
        mostrarMensaje(buf);
    }
    else
    {
        ralentizar = DURACION_RALENTIZAR;
        mostrarMensaje("RALENTIZAR: el tiempo va más lento");
    }
}

static void actualizarRalentizar(float dt)
{
    if (ralentizar > 0)
    {
        ralentizar -= dt;
        if (ralentizar <= 0)
        {
            ralentizar = 0;
            esperaRalentizar = ESPERA_RALENTIZAR;
        }
    }
    else if (esperaRalentizar > 0)
        esperaRalentizar -= dt;
    hud.ralentizarRestante = ralentizar;
    hud.ralentizarEspera = esperaRalentizar;
}

static void update(void)
{
    int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = (now - lastTime) / 1000.0f, dtMundo, fx, fz, rx, rz, mx = 0, mz = 0, len, tics;
    lastTime = now;
    if (dt > 0.1f)
        dt = 0.1f;

    if (enIntro)
    {
        if (actualizarIntro(dt))
        {
            enIntro = 0;
            hud.fundido = 1.0f;
            destinoTransicion = NIVEL_LOBBY;
            faseTransicion = 1;
        }
        glutPostRedisplay();
        return;
    }

    if (enFinal)
    {
        if (actualizarFinal(dt))
        {
            enFinal = 0;
            tiempoVictoria = 0.01f;
            hud.tiempoVictoria = tiempoVictoria;
        }
        glutPostRedisplay();
        return;
    }
    tiempoJuego += dt;
    if (tiempoMuerte > 0)
    {
        tiempoMuerte -= dt;
        hud.tiempoMuerte = tiempoMuerte;
        if (tiempoMuerte <= 0)
        {
            tiempoMuerte = 0;
            hud.tiempoMuerte = 0;
            if (nivel->tipo == SALA_JEFE)
                reintentarJefe();
            else
                reiniciarProgreso();
        }
        glutPostRedisplay();
        return;
    }
    actualizarTransicion(dt);
    if (tiempoVictoria > 0)
    {
        tiempoVictoria += dt;
        hud.tiempoVictoria = tiempoVictoria;
        glutPostRedisplay();
        return;
    }
    actualizarRalentizar(dt);
    if (delatado > 0)
        delatado -= dt;
    dtMundo = ralentizar > 0 ? dt * ESCALA_RALENTIZAR : dt;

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
    if (len > 0.001f && destinoTransicion < 0)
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
    empujarJugadorJefe();
    empujarJugadorObjetos();
    empujarJugadorPuzzles();
    colisionBordes(&px, &pz, RADIO_JUGADOR);
    if (destinoTransicion < 0)
    {
        revisarPuertas();
        recogerBotiquines();
    }

    tics = dt * MOV_VEL_TIC;
    if (armaActual == ARMA_LINTERNA)
    {
        int fuego = keys[' '] || mouseFire;
        if (fuego && !fuegoPrevio && destinoTransicion < 0 && !interactuarMano())
            mostrarMensaje("*clic* El arma no responde. Solo funciona la luz");
        fuegoPrevio = fuego;
    }
    tickWeapon(tics, keys[' '] || mouseFire);
    tickRecarga(dt);
    actualizarEnemigos(dtMundo * MOV_VEL_TIC, dtMundo);
    actualizarObjetos(dtMundo * MOV_VEL_TIC);
    actualizarPuzzles(dtMundo);
    actualizarJefe(dtMundo);
    luzAmbiente = jefeOscuridad() ? 0.015f : nivel->ambiente;
    if (jefeDerrotado() && tiempoVictoria <= 0 && !enFinal)
    {
        enFinal = 1;
        iniciarFinal();
        hud.tiempoMensaje = 0;
    }
    actualizarTienda();
    actualizarInvisibilidad(dt);

    if (nivel->tipo == SALA_COMBATE && !salaTerminada && enemigosVivos() == 0)
        completarSala("Todos los enemigos eliminados. SALA COMPLETADA");

    flashDanio -= dt * 1.5f;
    if (flashDanio < 0)
        flashDanio = 0;
    hud.flashBonus -= dt * 1.2f;
    if (hud.flashBonus < 0)
        hud.flashBonus = 0;
    if (hud.tiempoMensaje > 0)
        hud.tiempoMensaje -= dt;
    if (hud.tiempoIntro > 0)
        hud.tiempoIntro -= dt;
    if (hud.mapaVisible > 0)
        hud.mapaVisible -= dt;
    if (hud.mapaEspera > 0)
        hud.mapaEspera -= dt;
    if (salud <= 0 && tiempoMuerte <= 0)
    {
        salud = 0;
        tiempoMuerte = 3.0f;
    }

    glutPostRedisplay();
}

static void keyDown(unsigned char k, int x, int y)
{
    (void)x;
    (void)y;
    if (k == 27)
        exit(0);
    if (enIntro)
    {
        if (k == 13 || k == ' ')
            saltarIntro();
        return;
    }
    if (enFinal)
    {
        if (k == 13 || k == ' ')
            saltarFinal();
        return;
    }
    if (tiempoVictoria > 0)
    {
        if (tiempoVictoria > 2.0f && (k == 's' || k == 'S'))
            volverAJugar();
        else if (tiempoVictoria > 2.0f && (k == 'n' || k == 'N'))
            exit(0);
        return;
    }
    if (k >= 'A' && k <= 'Z')
        k = k - 'A' + 'a';
    if (tiendaAbierta())
    {
        if (k >= '1' && k <= '4')
            comprarObjeto(k - '1');
        else if (k == 13)
            cerrarTienda();
        else
            keys[k] = 1;
        return;
    }
    if (k == 'r')
        iniciarRecarga();
    if (k == '3')
        cambiarArma(ARMA_METRALLETA);
    if (k == 'v')
        activarInvisibilidad();
    if (k == '1')
        cambiarArma(ARMA_PISTOLA);
    if (k == '2')
        cambiarArma(ARMA_MANO);
    if (k == 'f')
    {
        alternarLinterna();
        if (armaActual == ARMA_LINTERNA && !linternaEncendida() && !avisoOscuridad)
        {
            mostrarMensaje("Apagaste la luz. En la oscuridad no te ven... salvo que estén muy cerca");
            avisoOscuridad = 1;
        }
    }
    if (k == 'm')
        abrirMapa();
    if (k == 'c')
        activarRalentizar();
    if (k == 'n')
        cargarNivel(nivelActual, -1);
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
    if (!enIntro)
        pAngle += (x - cx) * SENS_MOUSE;
    glutWarpPointer(cx, cy);
}

static void mouseButton(int button, int state, int x, int y)
{
    (void)x;
    (void)y;
    if (enIntro || enFinal)
    {
        if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN)
        {
            if (enIntro)
                saltarIntro();
            else
                saltarFinal();
        }
        return;
    }
    if (button == GLUT_LEFT_BUTTON)
        mouseFire = (state == GLUT_DOWN);
    if ((button == 3 || button == 4) && state == GLUT_DOWN)
        alternarArma();
}

static void prepararLuces(void)
{
    int i;
    limpiarLuces();
    if (!jefeOscuridad())
        lucesObjetos();
    lucesEnemigos();
    lucesPuzzles();
    lucesJefe();
    for (i = 0; i < nFocos && !jefeOscuridad(); i++)
    {
        if (focoTipo[i] == FOCO_TENUE)
            agregarLuz(focoX[i], PARED - 1.2f, focoZ[i], 0.45f, 0.55f, 0.9f, 4.5f, 0.5f);
        else
            agregarLuz(focoX[i], PARED - 0.6f, focoZ[i], 1.0f, 0.88f, 0.65f, 7.5f, 1.0f);
    }
    configurarLinterna(linternaEncendida(),
                       px + sinf(pAngle) * 0.3f, ALTURA_OJO - 0.2f, pz - cosf(pAngle) * 0.3f,
                       sinf(pAngle), -0.12f, -cosf(pAngle));
}

static void dibujarFocos(void)
{
    int i;
    glBegin(GL_QUADS);
    for (i = 0; i < nFocos; i++)
    {
        float x = focoX[i], z = focoZ[i], t = 0.25f, y = PARED - 0.01f;
        if (focoTipo[i] == FOCO_TENUE)
        {
            float k = 0.45f + 0.05f * sinf(tiempoJuego * 3.0f);
            glColor3f(0.35f * k, 0.45f * k, 0.8f * k);
        }
        else
            glColor3f(1.0f, 0.92f, 0.7f);
        glVertex3f(x - t, y, z - t);
        glVertex3f(x + t, y, z - t);
        glVertex3f(x + t, y, z + t);
        glVertex3f(x - t, y, z + t);
    }
    glEnd();
}

static void display(void)
{
    float lx = sinf(pAngle), lz = -cosf(pAngle);
    if (enIntro)
    {
        dibujarIntro();
        glutSwapBuffers();
        return;
    }
    if (enFinal)
    {
        dibujarFinal();
        glutSwapBuffers();
        return;
    }
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(65.0, (double)winW / winH, 0.05, 100.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gluLookAt(px, ALTURA_OJO, pz, px + lx, ALTURA_OJO, pz + lz, 0, 1, 0);
    glEnable(GL_DEPTH_TEST);

    if (nivel->niebla > 0)
    {
        GLfloat negro[4] = {0, 0, 0, 1};
        glEnable(GL_FOG);
        glFogfv(GL_FOG_COLOR, negro);
        glFogi(GL_FOG_MODE, GL_LINEAR);
        glFogf(GL_FOG_START, 2.0f);
        glFogf(GL_FOG_END, nivel->niebla);
    }
    else
        glDisable(GL_FOG);

    prepararLuces();
    dibujartyp();
    dibujarParedes();
    dibujarFocos();
    dibujarPuzzles();
    dibujarJefe();

    glEnable(GL_TEXTURE_2D);
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, 0.5f);
    dibujarObjetos();
    dibujarEnemigos();
    dibujarSpritesPuzzles();
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_FOG);

    dibujarArma(balanceo, cant_balanceo);
    dibujarLlaveCargada(balanceo, cant_balanceo);
    dibujarHUD(&hud);
    dibujarTienda();
    glutSwapBuffers();
}
