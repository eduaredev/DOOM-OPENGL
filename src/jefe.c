#include "jefe.h"
#include "niveles.h"
#include "escenario.h"
#include "iluminacion.h"
#include "enemigos.h"
#include "objetos.h"
#define MAX_PUNTOS 480
#define MAX_TRI 900
#define MAX_BORDE 64
#define ANILLOS 10
#define ESCALA_CARA 0.0077f
#define ALTURA_JEFE 2.05f
#define RADIO_JEFE 1.35f
#define MAX_APARICIONES_JEFE 8
#define MAX_CURAS_JEFE 8
#define MAX_ORBES 48
#define MAX_BOMBAS 16
#define MAX_ONDAS 3
#define LIMITE_ESBIRROS 10

typedef enum
{
    ZONA_PIEL,
    ZONA_CONTORNO,
    ZONA_OJO,
    ZONA_BOCA,
    ZONA_NARIZ,
    ZONA_CEJAS
} ZonaCara;

typedef enum
{
    RAYO_NADA,
    RAYO_CARGA,
    RAYO_DISPARO
} EstadoRayo;

typedef enum
{
    ATQ_RAYO,
    ATQ_ORBES,
    ATQ_EMBESTIDA,
    ATQ_ONDA,
    ATQ_BOMBAS
} Ataque;

typedef struct
{
    float x, y, z, dx, dz, vida;
    int activo;
} Orbe;

typedef struct
{
    float x, z, t;
    int activa;
} Bomba;

typedef struct
{
    float x, z, radio, hueco[3];
    int activa, golpeo;
} Onda;

static const char *archivos[4] = {
    "assets/jefe/puntos3D.txt",
    "assets/jefe/puntos3D_feliz.txt",
    "assets/jefe/puntos3D_triste.txt",
    "assets/jefe/puntos3D_enojado.txt"};
static const int pContorno[] = {10, 338, 297, 332, 284, 251, 389, 356, 454, 323, 361, 288, 397, 365, 379, 378, 400, 377, 152, 148, 176, 149, 150, 136, 172, 58, 132, 93, 234, 127, 162, 21, 54, 103, 67, 109};
static const int pOjoDer[] = {33, 7, 163, 144, 145, 153, 154, 155, 133, 173, 157, 158, 159, 160, 161, 246};
static const int pOjoIzq[] = {362, 382, 381, 380, 374, 373, 390, 249, 263, 466, 388, 387, 386, 385, 384, 398};
static const int pBoca[] = {0, 11, 12, 13, 14, 15, 16, 17, 37, 38, 39, 40, 41, 42, 61, 62, 72, 73, 74, 76, 77, 78, 80, 81, 82, 84, 85, 86, 87, 88, 89, 90, 91, 95, 96, 146, 178, 179, 180, 181, 183, 184, 185, 191, 306, 267, 268, 269, 270, 271, 272, 291, 292, 302, 303, 304, 307, 308, 310, 311, 312, 314, 315, 316, 317, 318, 319, 320, 321, 324, 325, 375, 402, 403, 404, 405, 407, 408, 409, 415};
static const int pCejaIzq[] = {55, 221, 222, 65, 52, 223, 53, 224, 29, 27, 30, 28, 225, 46};
static const int pCejaDer[] = {441, 285, 258, 442, 443, 444, 295, 257, 259, 260, 445, 282, 283, 276};
static const int pNariz[] = {79, 238, 239, 20, 60, 166, 75, 458, 459, 309, 250, 290, 392, 289, 305};
static float expresiones[4][MAX_PUNTOS][3];
static float actual[MAX_PUNTOS][3];
static int nPuntos, nTri, cargado;
static int tri[MAX_TRI][3];
static int zona[MAX_PUNTOS];
static int bordes[4][MAX_BORDE];
static int nBorde[4];
static int nBordes;
static int indiceContorno = -1;
static float craneo[ANILLOS][MAX_BORDE][3];
static float polo[3];
static float profundidad;
static float pesos[4], pesosObjetivo[4];
static int expresionManual = -1;
static int expresionActual;
static int presente, derrotado;
static float jx, jz, jy, angulo;
static int vida;
static FaseJefe fase;
static float reloj, relojAtaque, relojGolpe, relojInvocar, relojEscudo, relojMuerte, golpeado;
static float tiempoDolor, tiempoAlegria, tiempoAtacando, tiempoInvocando;
static int escudo, oleada;
static EstadoRayo rayo;
static float rayoTiempo, rayoAngulo, rayoLargo, danioAcumulado;
static float aparX[MAX_APARICIONES_JEFE], aparZ[MAX_APARICIONES_JEFE];
static int nApar;
static float curaX[MAX_CURAS_JEFE], curaZ[MAX_CURAS_JEFE];
static int nCuras;
static Orbe orbes[MAX_ORBES];
static Bomba bombas[MAX_BOMBAS];
static Onda ondas[MAX_ONDAS];
static int embistiendo, golpeEmbestida;
static float embestidaT, embestidaDx, embestidaDz;
static int modoFinal;
static float explosionFinal, grietasFinal;
static int contadorTri;

static void colorZona(int z, float out[3]);
static void etiquetar(const int *indices, int cantidad, int z);
static int leerPuntos(const char *ruta, float destino[MAX_PUNTOS][3]);
static int leerTriangulos(const char *ruta);
static int cuentaArista(int a, int b);
static void buscarBordes(void);
static void convertirALocal(void);
void cargarJefe(void);
static void mezclarExpresiones(void);
static void generarCraneo(void);
static void aMundo(const float l[3], float w[3]);
static void normalMundo(const float n[3], float w[3]);
static float hashTri(int i);
static void dibujarTri(const float a[3], const float b[3], const float c[3], const float color[3], float emision);
static void ojoCentro(int i, float out[3]);
static int ojosBrillan(void);
static void dibujarIris(int centro, int a, int b);
static void dibujarCabeza(void);
static void ojoMundo(int i, float w[3]);
static void bocaMundo(float w[3]);
static void dibujarRayo(void);
static void dibujarEscudo(void);
static void cuadroBrillo(float x, float y, float z, float t, float r, float g, float b, float a);
static int enHueco(const Onda *o, float a);
static void dibujarAtaques(void);
void dibujarJefe(void);
void dibujarCabezaFinal(float explosion, float grietas, float t);
static void limpiarAtaques(void);
void reiniciarJefe(void);
void colocarJefe(float x, float z);
void agregarAparicionJefe(float x, float z);
void agregarCuraJefe(float x, float z);
int jefePresente(void);
int jefeDerrotado(void);
int jefeOscuridad(void);
int jefeEscudo(void);
FaseJefe jefeFase(void);
float jefeVidaFraccion(void);
int expresionJefe(void);
const char *nombreExpresionJefe(void);
const char *nombreFaseJefe(void);
void posicionJefe(float *x, float *y, float *z, float *a);
void fijarExpresionManual(int e);
static void golpearJugador(int danio);
static void soltarCuras(void);
static void invocar(int zombies, int imps);
static void cambiarFase(FaseJefe nueva);
static float anguloHacia(float x, float z);
static float diferenciaAngulo(float a, float b);
static void girarHacia(float objetivo, float velocidad, float dt);
static int jefeVeJugador(void);
static void moverJefe(float dt, float distanciaDeseada, float velocidad);
static void actualizarRayo(float dt);
static void lanzarOrbes(int cantidad, float abanico);
static void lanzarBombas(int cantidad);
static void lanzarOnda(void);
static void iniciarAtaque(Ataque a);
static void elegirAtaque(void);
static void actualizarEmbestida(float dt);
static void actualizarProyectiles(float dt);
static int expresionFase(void);
static void actualizarExpresion(float dt);
static void bajarReloj(float *r, float dt);
static void invocacionPeriodica(float dt, int zombies, int imps, float cada);
void actualizarJefe(float dt);
void lucesJefe(void);
float rayoJefe(float ox, float oz, float dx, float dz, float maxd);
void danarJefe(int danio);
void empujarJugadorJefe(void);

static void colorZona(int z, float out[3])
{
    switch (z)
    {
    case ZONA_BOCA:
        out[0] = out[1] = out[2] = 192.0f / 255.0f;
        break;
    case ZONA_OJO:
        out[0] = out[1] = out[2] = 1.0f;
        break;
    case ZONA_NARIZ:
    case ZONA_CONTORNO:
    case ZONA_CEJAS:
        out[0] = out[1] = out[2] = 0.04f;
        break;
    default:
        out[0] = 227.0f / 255.0f;
        out[1] = 228.0f / 255.0f;
        out[2] = 229.0f / 255.0f;
        break;
    }
}

static void etiquetar(const int *indices, int cantidad, int z)
{
    int i;
    for (i = 0; i < cantidad; i++)
        if (indices[i] < nPuntos)
            zona[indices[i]] = z;
}

static int leerPuntos(const char *ruta, float destino[MAX_PUNTOS][3])
{
    FILE *f = fopen(ruta, "r");
    int n, i;
    if (!f)
    {
        fprintf(stderr, "No encontre %s\n", ruta);
        return 0;
    }
    if (fscanf(f, "%d", &n) != 1 || n > MAX_PUNTOS)
    {
        fclose(f);
        return 0;
    }
    for (i = 0; i < n; i++)
        if (fscanf(f, "%f %f %f", &destino[i][0], &destino[i][1], &destino[i][2]) != 3)
            break;
    fclose(f);
    return i;
}

static int leerTriangulos(const char *ruta)
{
    FILE *f = fopen(ruta, "r");
    int n, i;
    if (!f)
    {
        fprintf(stderr, "No encontre %s\n", ruta);
        return 0;
    }
    if (fscanf(f, "%d", &n) != 1 || n > MAX_TRI)
    {
        fclose(f);
        return 0;
    }
    for (i = 0; i < n; i++)
        if (fscanf(f, "%d %d %d", &tri[i][0], &tri[i][1], &tri[i][2]) != 3)
            break;
    fclose(f);
    return i;
}

static int cuentaArista(int a, int b)
{
    int i, n = 0;
    for (i = 0; i < nTri; i++)
    {
        int *t = tri[i];
        if ((t[0] == a || t[1] == a || t[2] == a) && (t[0] == b || t[1] == b || t[2] == b))
            n++;
    }
    return n;
}

static void buscarBordes(void)
{
    static int aristaA[400], aristaB[400], usada[400];
    int nAristas = 0, i, k;
    for (i = 0; i < nTri; i++)
        for (k = 0; k < 3; k++)
        {
            int a = tri[i][k], b = tri[i][(k + 1) % 3];
            if (cuentaArista(a, b) == 1 && nAristas < 400)
            {
                aristaA[nAristas] = a;
                aristaB[nAristas] = b;
                usada[nAristas] = 0;
                nAristas++;
            }
        }
    nBordes = 0;
    for (i = 0; i < nAristas && nBordes < 4; i++)
    {
        int inicio, actualV, n = 0, avanzo = 1;
        if (usada[i])
            continue;
        usada[i] = 1;
        inicio = aristaA[i];
        actualV = aristaB[i];
        bordes[nBordes][n++] = inicio;
        while (actualV != inicio && avanzo && n < MAX_BORDE)
        {
            bordes[nBordes][n++] = actualV;
            avanzo = 0;
            for (k = 0; k < nAristas; k++)
            {
                if (usada[k])
                    continue;
                if (aristaA[k] == actualV)
                {
                    usada[k] = 1;
                    actualV = aristaB[k];
                    avanzo = 1;
                    break;
                }
                if (aristaB[k] == actualV)
                {
                    usada[k] = 1;
                    actualV = aristaA[k];
                    avanzo = 1;
                    break;
                }
            }
        }
        nBorde[nBordes] = n;
        for (k = 0; k < n; k++)
            if (bordes[nBordes][k] == 10)
                indiceContorno = nBordes;
        nBordes++;
    }
}

static void convertirALocal(void)
{
    int e, i, n = (int)(sizeof pContorno / sizeof pContorno[0]);
    float cx = 0, cy = 0, cz = 0, minX = 1e9f, maxX = -1e9f;
    for (i = 0; i < n; i++)
    {
        cx += expresiones[0][pContorno[i]][0];
        cy += expresiones[0][pContorno[i]][1];
        cz += expresiones[0][pContorno[i]][2];
        if (expresiones[0][pContorno[i]][0] < minX)
            minX = expresiones[0][pContorno[i]][0];
        if (expresiones[0][pContorno[i]][0] > maxX)
            maxX = expresiones[0][pContorno[i]][0];
    }
    cx /= n;
    cy /= n;
    cz /= n;
    profundidad = (maxX - minX) * ESCALA_CARA * 0.72f;
    for (e = 0; e < 4; e++)
        for (i = 0; i < nPuntos; i++)
        {
            float x = expresiones[e][i][0], y = expresiones[e][i][1], z = expresiones[e][i][2];
            expresiones[e][i][0] = -(x - cx) * ESCALA_CARA;
            expresiones[e][i][1] = (cy - y) * ESCALA_CARA;
            expresiones[e][i][2] = -(z - cz) * ESCALA_CARA + profundidad * 0.42f;
        }
}

void cargarJefe(void)
{
    int e, n;
    cargado = 0;
    nPuntos = leerPuntos(archivos[0], expresiones[0]);
    if (nPuntos < 468)
        return;
    for (e = 1; e < 4; e++)
    {
        n = leerPuntos(archivos[e], expresiones[e]);
        if (n < nPuntos)
            memcpy(expresiones[e], expresiones[0], sizeof expresiones[0]);
    }
    nTri = leerTriangulos("assets/jefe/aristas3D.txt");
    if (nTri <= 0)
        return;
    memset(zona, 0, sizeof zona);
    etiquetar(pContorno, (int)(sizeof pContorno / sizeof pContorno[0]), ZONA_CONTORNO);
    etiquetar(pOjoDer, (int)(sizeof pOjoDer / sizeof pOjoDer[0]), ZONA_OJO);
    etiquetar(pOjoIzq, (int)(sizeof pOjoIzq / sizeof pOjoIzq[0]), ZONA_OJO);
    etiquetar(pBoca, (int)(sizeof pBoca / sizeof pBoca[0]), ZONA_BOCA);
    etiquetar(pCejaIzq, (int)(sizeof pCejaIzq / sizeof pCejaIzq[0]), ZONA_CEJAS);
    etiquetar(pCejaDer, (int)(sizeof pCejaDer / sizeof pCejaDer[0]), ZONA_CEJAS);
    etiquetar(pNariz, (int)(sizeof pNariz / sizeof pNariz[0]), ZONA_NARIZ);
    convertirALocal();
    buscarBordes();
    cargado = indiceContorno >= 0;
}

static void mezclarExpresiones(void)
{
    int i, e;
    float total = pesos[0] + pesos[1] + pesos[2] + pesos[3];
    if (total <= 0)
        total = 1;
    for (i = 0; i < nPuntos; i++)
    {
        actual[i][0] = actual[i][1] = actual[i][2] = 0;
        for (e = 0; e < 4; e++)
        {
            float w = pesos[e] / total;
            actual[i][0] += expresiones[e][i][0] * w;
            actual[i][1] += expresiones[e][i][1] * w;
            actual[i][2] += expresiones[e][i][2] * w;
        }
    }
}

static void generarCraneo(void)
{
    const int *c = bordes[indiceContorno];
    int n = nBorde[indiceContorno], i, k;
    float cx = 0, cy = 0, cz = 0;
    for (i = 0; i < n; i++)
    {
        cx += actual[c[i]][0];
        cy += actual[c[i]][1];
        cz += actual[c[i]][2];
    }
    cx /= n;
    cy /= n;
    cz /= n;
    for (k = 0; k < ANILLOS; k++)
    {
        float th = (k + 1) / (float)(ANILLOS + 1) * PI / 2;
        float fxy = powf(cosf(th), 0.55f) * (1.0f + 0.12f * sinf(2 * th));
        for (i = 0; i < n; i++)
        {
            const float *p = actual[c[i]];
            craneo[k][i][0] = cx + (p[0] - cx) * fxy;
            craneo[k][i][1] = cy + (p[1] - cy) * fxy + 0.12f * sinf(2 * th);
            craneo[k][i][2] = cz + (p[2] - cz) * cosf(th) - profundidad * sinf(th);
        }
    }
    polo[0] = cx;
    polo[1] = cy + 0.05f;
    polo[2] = cz - profundidad;
}

static void aMundo(const float l[3], float w[3])
{
    float s = sinf(angulo), co = cosf(angulo);
    w[0] = jx + l[0] * co + l[2] * s;
    w[1] = jy + l[1];
    w[2] = jz - l[0] * s + l[2] * co;
}

static void normalMundo(const float n[3], float w[3])
{
    float s = sinf(angulo), co = cosf(angulo);
    w[0] = n[0] * co + n[2] * s;
    w[1] = n[1];
    w[2] = -n[0] * s + n[2] * co;
}

static float hashTri(int i)
{
    unsigned h = (unsigned)i * 2654435761u;
    h ^= h >> 13;
    h *= 1274126177u;
    h ^= h >> 16;
    return (float)(h & 0xFFFF) / 65535.0f;
}

static void dibujarTri(const float a[3], const float b[3], const float c[3], const float color[3], float emision)
{
    float u[3], v[3], n[3], len, centro[3], pa[3], pb[3], pc[3], wa[3], wb[3], wc[3], wn[3], wcen[3], luz[3];
    int i, id = contadorTri++;
    u[0] = b[0] - a[0];
    u[1] = b[1] - a[1];
    u[2] = b[2] - a[2];
    v[0] = c[0] - a[0];
    v[1] = c[1] - a[1];
    v[2] = c[2] - a[2];
    n[0] = u[1] * v[2] - u[2] * v[1];
    n[1] = u[2] * v[0] - u[0] * v[2];
    n[2] = u[0] * v[1] - u[1] * v[0];
    len = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
    if (len < 1e-9f)
        return;
    n[0] /= len;
    n[1] /= len;
    n[2] /= len;
    centro[0] = (a[0] + b[0] + c[0]) / 3;
    centro[1] = (a[1] + b[1] + c[1]) / 3;
    centro[2] = (a[2] + b[2] + c[2]) / 3;
    if (n[0] * centro[0] + n[1] * centro[1] + n[2] * centro[2] < 0)
    {
        n[0] = -n[0];
        n[1] = -n[1];
        n[2] = -n[2];
    }
    for (i = 0; i < 3; i++)
    {
        pa[i] = a[i];
        pb[i] = b[i];
        pc[i] = c[i];
    }
    if (modoFinal && explosionFinal > 0)
    {
        float h = hashTri(id), lc = sqrtf(centro[0] * centro[0] + centro[1] * centro[1] + centro[2] * centro[2]) + 1e-3f;
        float vel = 1.5f + 3.5f * h, s = 1.0f - fminf(explosionFinal * 0.3f, 0.85f), off[3];
        off[0] = centro[0] / lc * explosionFinal * vel;
        off[1] = centro[1] / lc * explosionFinal * vel - 0.9f * explosionFinal * explosionFinal;
        off[2] = centro[2] / lc * explosionFinal * vel;
        for (i = 0; i < 3; i++)
        {
            pa[i] = centro[i] + (a[i] - centro[i]) * s + off[i];
            pb[i] = centro[i] + (b[i] - centro[i]) * s + off[i];
            pc[i] = centro[i] + (c[i] - centro[i]) * s + off[i];
        }
    }
    if (modoFinal)
    {
        float l = n[0] * 0.35f + n[1] * 0.45f + n[2] * 0.82f, k = 0.18f + 0.8f * (l > 0 ? l : 0);
        luz[0] = luz[1] = luz[2] = k;
        if (hashTri(id * 7 + 3) < grietasFinal)
        {
            float g = 0.7f + 0.3f * sinf(reloj * 25.0f + id);
            luz[0] += 1.6f * g;
            luz[1] += 0.25f * g;
        }
        colorIluminado(color[0], color[1], color[2], luz);
        glVertex3fv(pa);
        glVertex3fv(pb);
        glVertex3fv(pc);
        return;
    }
    aMundo(pa, wa);
    aMundo(pb, wb);
    aMundo(pc, wc);
    aMundo(centro, wcen);
    normalMundo(n, wn);
    luzSinSombra(wcen[0], wcen[1], wcen[2], wn[0], wn[1], wn[2], luz);
    {
        float relieve = n[0] * 0.35f + n[1] * 0.55f + n[2] * 0.76f, k = fase == FASE_OSCURIDAD ? 0.05f : 0.22f;
        for (i = 0; i < 3; i++)
            luz[i] = fminf(luz[i] * 0.62f, 1.15f) + k * (relieve > 0 ? relieve : 0) - 0.04f;
    }
    luz[0] += emision;
    luz[1] += emision * 0.2f;
    luz[2] += emision * 0.2f;
    if (golpeado > 0)
    {
        luz[0] += golpeado * 2.5f;
        luz[1] *= 0.6f;
        luz[2] *= 0.6f;
    }
    if (escudo)
    {
        luz[0] = luz[0] * 0.7f + 0.15f;
        luz[2] = luz[2] * 0.7f + 0.45f;
    }
    colorIluminado(color[0], color[1], color[2], luz);
    glVertex3fv(wa);
    glVertex3fv(wb);
    glVertex3fv(wc);
}

static void ojoCentro(int i, float out[3])
{
    out[0] = actual[i][0];
    out[1] = actual[i][1];
    out[2] = actual[i][2] + 0.01f;
}

static int ojosBrillan(void)
{
    if (modoFinal)
        return grietasFinal > 0;
    return rayo != RAYO_NADA || fase == FASE_FURIA || fase == FASE_OSCURIDAD;
}

static void dibujarIris(int centro, int a, int b)
{
    float c[3], w[3], r, dx, dy;
    int i;
    if (centro >= nPuntos || a >= nPuntos || b >= nPuntos)
        return;
    ojoCentro(centro, c);
    dx = actual[a][0] - actual[centro][0];
    dy = actual[a][1] - actual[centro][1];
    r = sqrtf(dx * dx + dy * dy);
    dx = actual[b][0] - actual[centro][0];
    dy = actual[b][1] - actual[centro][1];
    if (sqrtf(dx * dx + dy * dy) > r)
        r = sqrtf(dx * dx + dy * dy);
    if (r < 0.03f)
        r = 0.05f;
    glBegin(GL_TRIANGLE_FAN);
    if (ojosBrillan())
        glColor3f(1.0f, 0.15f + 0.1f * sinf(reloj * 20), 0.05f);
    else
        glColor3f(0.05f, 0.05f, 0.06f);
    aMundo(c, w);
    glVertex3fv(w);
    for (i = 0; i <= 16; i++)
    {
        float p[3], a2 = i / 16.0f * 2 * PI;
        p[0] = c[0] + cosf(a2) * r;
        p[1] = c[1] + sinf(a2) * r;
        p[2] = c[2] + 0.02f;
        aMundo(p, w);
        glVertex3fv(w);
    }
    glEnd();
}

static void dibujarCabeza(void)
{
    int i, k, b;
    const int *c = bordes[indiceContorno];
    int n = nBorde[indiceContorno];
    float color[3], piel[3];
    float emision = fase == FASE_OSCURIDAD && !modoFinal ? 0.04f : 0.0f;
    colorZona(ZONA_PIEL, piel);
    contadorTri = 0;
    glBegin(GL_TRIANGLES);
    for (i = 0; i < nTri; i++)
    {
        int a = tri[i][0], bb = tri[i][1], cc = tri[i][2], z = ZONA_PIEL;
        if (zona[a] == zona[bb] && zona[bb] == zona[cc] && zona[a] != ZONA_PIEL)
            z = zona[a];
        colorZona(z, color);
        dibujarTri(actual[a], actual[bb], actual[cc], color, emision);
    }
    for (i = 0; i < n; i++)
    {
        int j = (i + 1) % n;
        dibujarTri(actual[c[i]], actual[c[j]], craneo[0][j], piel, emision);
        dibujarTri(actual[c[i]], craneo[0][j], craneo[0][i], piel, emision);
        for (k = 0; k + 1 < ANILLOS; k++)
        {
            dibujarTri(craneo[k][i], craneo[k][j], craneo[k + 1][j], piel, emision);
            dibujarTri(craneo[k][i], craneo[k + 1][j], craneo[k + 1][i], piel, emision);
        }
        dibujarTri(craneo[ANILLOS - 1][i], craneo[ANILLOS - 1][j], polo, piel, emision);
    }
    for (b = 0; b < nBordes; b++)
    {
        float cen[3] = {0, 0, 0};
        int esBoca = 0;
        if (b == indiceContorno)
            continue;
        for (i = 0; i < nBorde[b]; i++)
        {
            cen[0] += actual[bordes[b][i]][0];
            cen[1] += actual[bordes[b][i]][1];
            cen[2] += actual[bordes[b][i]][2];
            if (zona[bordes[b][i]] == ZONA_BOCA)
                esBoca = 1;
        }
        cen[0] /= nBorde[b];
        cen[1] /= nBorde[b];
        cen[2] = cen[2] / nBorde[b] - 0.03f;
        if (esBoca)
        {
            color[0] = 0.12f;
            color[1] = 0.03f;
            color[2] = 0.03f;
        }
        else
            color[0] = color[1] = color[2] = 0.95f;
        for (i = 0; i < nBorde[b]; i++)
            dibujarTri(actual[bordes[b][i]], actual[bordes[b][(i + 1) % nBorde[b]]], cen, color, esBoca ? 0.0f : 0.15f);
    }
    glEnd();
    if (!modoFinal || explosionFinal <= 0)
    {
        dibujarIris(468, 469, 470);
        dibujarIris(473, 474, 475);
    }
}

static void ojoMundo(int i, float w[3])
{
    float c[3];
    if (i >= nPuntos)
        i = 1;
    ojoCentro(i, c);
    aMundo(c, w);
}

static void bocaMundo(float w[3])
{
    float c[3] = {0, 0, 0};
    int i, n = 0;
    for (i = 0; i < nPuntos && i < 468; i++)
        if (zona[i] == ZONA_BOCA)
        {
            c[0] += actual[i][0];
            c[1] += actual[i][1];
            c[2] += actual[i][2];
            n++;
        }
    if (n == 0)
        n = 1;
    c[0] /= n;
    c[1] /= n;
    c[2] = c[2] / n + 0.2f;
    aMundo(c, w);
}

static void dibujarRayo(void)
{
    float ojos[2][3], dx = sinf(rayoAngulo), dz = cosf(rayoAngulo), rx = cosf(pAngle), rz = sinf(pAngle);
    int k, capa;
    if (rayo == RAYO_NADA)
        return;
    ojoMundo(468, ojos[0]);
    ojoMundo(473, ojos[1]);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    for (k = 0; k < 2; k++)
    {
        float *o = ojos[k];
        float fx = o[0] + dx * rayoLargo, fy = ALTURA_OJO, fz = o[2] + dz * rayoLargo;
        for (capa = 0; capa < 2; capa++)
        {
            float ancho = rayo == RAYO_CARGA ? 0.02f : (capa == 0 ? 0.22f : 0.07f);
            float alfa = rayo == RAYO_CARGA ? 0.35f + 0.3f * sinf(reloj * 30) : (capa == 0 ? 0.35f : 0.95f);
            glBegin(GL_QUADS);
            if (capa == 0)
                glColor4f(1.0f, 0.1f, 0.05f, alfa);
            else
                glColor4f(1.0f, 0.85f, 0.7f, alfa);
            glVertex3f(o[0] - rx * ancho, o[1] - ancho, o[2] - rz * ancho);
            glVertex3f(o[0] + rx * ancho, o[1] + ancho, o[2] + rz * ancho);
            glVertex3f(fx + rx * ancho, fy + ancho, fz + rz * ancho);
            glVertex3f(fx - rx * ancho, fy - ancho, fz - rz * ancho);
            glVertex3f(o[0] - rx * ancho, o[1] + ancho, o[2] - rz * ancho);
            glVertex3f(o[0] + rx * ancho, o[1] - ancho, o[2] + rz * ancho);
            glVertex3f(fx + rx * ancho, fy - ancho, fz + rz * ancho);
            glVertex3f(fx - rx * ancho, fy + ancho, fz - rz * ancho);
            glEnd();
        }
    }
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

static void dibujarEscudo(void)
{
    int i, j;
    float pulso = 0.25f + 0.1f * sinf(reloj * 6);
    if (!escudo)
        return;
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    glColor4f(0.4f, 0.3f, 1.0f, pulso);
    for (j = 0; j < 8; j++)
    {
        float t0 = j / 8.0f * PI - PI / 2, t1 = (j + 1) / 8.0f * PI - PI / 2;
        glBegin(GL_QUAD_STRIP);
        for (i = 0; i <= 16; i++)
        {
            float a = i / 16.0f * 2 * PI, r = RADIO_JEFE + 0.35f;
            glVertex3f(jx + cosf(a) * cosf(t0) * r, jy + sinf(t0) * r, jz + sinf(a) * cosf(t0) * r);
            glVertex3f(jx + cosf(a) * cosf(t1) * r, jy + sinf(t1) * r, jz + sinf(a) * cosf(t1) * r);
        }
        glEnd();
    }
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

static void cuadroBrillo(float x, float y, float z, float t, float r, float g, float b, float a)
{
    float rx = cosf(pAngle) * t, rz = sinf(pAngle) * t;
    glColor4f(r, g, b, a);
    glVertex3f(x - rx, y - t, z - rz);
    glVertex3f(x + rx, y - t, z + rz);
    glVertex3f(x + rx, y + t, z + rz);
    glVertex3f(x - rx, y + t, z - rz);
}

static int enHueco(const Onda *o, float a)
{
    int k;
    for (k = 0; k < 3; k++)
    {
        float d = a - o->hueco[k];
        while (d > PI)
            d -= 2 * PI;
        while (d < -PI)
            d += 2 * PI;
        if (fabsf(d) < 0.42f)
            return 1;
    }
    return 0;
}

static void dibujarAtaques(void)
{
    int i, k;
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    glBegin(GL_QUADS);
    for (i = 0; i < MAX_ORBES; i++)
        if (orbes[i].activo)
        {
            float p = 0.8f + 0.2f * sinf(reloj * 30 + i);
            cuadroBrillo(orbes[i].x, orbes[i].y, orbes[i].z, 0.42f * p, 0.5f, 1.0f, 0.2f, 0.45f);
            cuadroBrillo(orbes[i].x, orbes[i].y, orbes[i].z, 0.18f, 0.9f, 1.0f, 0.7f, 0.95f);
        }
    glEnd();
    for (i = 0; i < MAX_BOMBAS; i++)
        if (bombas[i].activa)
        {
            float lleno = 1.0f - bombas[i].t / 1.6f, pul = 0.5f + 0.5f * sinf(reloj * (8 + 20 * lleno));
            glBegin(GL_TRIANGLE_FAN);
            glColor4f(1.0f, 0.15f, 0.05f, 0.35f + 0.3f * lleno);
            glVertex3f(bombas[i].x, 0.03f, bombas[i].z);
            for (k = 0; k <= 24; k++)
            {
                float a = k / 24.0f * 2 * PI;
                glVertex3f(bombas[i].x + cosf(a) * 1.6f * lleno, 0.03f, bombas[i].z + sinf(a) * 1.6f * lleno);
            }
            glEnd();
            glBegin(GL_QUAD_STRIP);
            for (k = 0; k <= 24; k++)
            {
                float a = k / 24.0f * 2 * PI;
                glColor4f(1.0f, 0.3f, 0.1f, 0.5f + 0.5f * pul);
                glVertex3f(bombas[i].x + cosf(a) * 1.45f, 0.04f, bombas[i].z + sinf(a) * 1.45f);
                glVertex3f(bombas[i].x + cosf(a) * 1.6f, 0.04f, bombas[i].z + sinf(a) * 1.6f);
            }
            glEnd();
        }
    for (i = 0; i < MAX_ONDAS; i++)
        if (ondas[i].activa)
        {
            const Onda *o = &ondas[i];
            glBegin(GL_QUADS);
            for (k = 0; k < 120; k++)
            {
                float a0 = k / 120.0f * 2 * PI, a1 = (k + 1) / 120.0f * 2 * PI;
                if (enHueco(o, (a0 + a1) / 2))
                    continue;
                glColor4f(0.3f, 0.9f, 1.0f, 0.85f);
                glVertex3f(o->x + sinf(a0) * o->radio, 0.02f, o->z + cosf(a0) * o->radio);
                glVertex3f(o->x + sinf(a1) * o->radio, 0.02f, o->z + cosf(a1) * o->radio);
                glColor4f(0.3f, 0.9f, 1.0f, 0.0f);
                glVertex3f(o->x + sinf(a1) * o->radio, 0.75f, o->z + cosf(a1) * o->radio);
                glVertex3f(o->x + sinf(a0) * o->radio, 0.75f, o->z + cosf(a0) * o->radio);
            }
            glEnd();
        }
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void dibujarJefe(void)
{
    if (!presente || !cargado)
        return;
    dibujarAtaques();
    if (derrotado)
        return;
    dibujarCabeza();
    dibujarRayo();
    dibujarEscudo();
}

void dibujarCabezaFinal(float explosion, float grietas, float t)
{
    float sx = jx, sy = jy, sz = jz, sa = angulo, sr = reloj, sp[4];
    if (!cargado)
        return;
    memcpy(sp, pesos, sizeof sp);
    jx = jy = jz = 0;
    angulo = 0;
    reloj = t;
    modoFinal = 1;
    explosionFinal = explosion;
    grietasFinal = grietas;
    memset(pesos, 0, sizeof pesos);
    pesos[EXP_TRISTE] = 1;
    mezclarExpresiones();
    generarCraneo();
    dibujarCabeza();
    modoFinal = 0;
    jx = sx;
    jy = sy;
    jz = sz;
    angulo = sa;
    reloj = sr;
    memcpy(pesos, sp, sizeof sp);
    mezclarExpresiones();
    generarCraneo();
}

static void limpiarAtaques(void)
{
    memset(orbes, 0, sizeof orbes);
    memset(bombas, 0, sizeof bombas);
    memset(ondas, 0, sizeof ondas);
    embistiendo = 0;
    rayo = RAYO_NADA;
}

void reiniciarJefe(void)
{
    presente = 0;
    derrotado = 0;
    nApar = 0;
    nCuras = 0;
    limpiarAtaques();
}

void colocarJefe(float x, float z)
{
    presente = 1;
    derrotado = 0;
    jx = x;
    jz = z;
    jy = ALTURA_JEFE;
    angulo = PI;
    vida = JEFE_VIDA;
    fase = FASE_RAYOS;
    reloj = 0;
    relojAtaque = 3.0f;
    relojGolpe = 0;
    relojInvocar = 12.0f;
    relojEscudo = 0;
    relojMuerte = 0;
    golpeado = 0;
    tiempoDolor = tiempoAlegria = tiempoAtacando = tiempoInvocando = 0;
    escudo = 0;
    oleada = 0;
    danioAcumulado = 0;
    limpiarAtaques();
    memset(pesos, 0, sizeof pesos);
    memset(pesosObjetivo, 0, sizeof pesosObjetivo);
    pesos[EXP_NEUTRAL] = 1;
    pesosObjetivo[EXP_NEUTRAL] = 1;
    expresionActual = EXP_NEUTRAL;
    if (cargado)
    {
        mezclarExpresiones();
        generarCraneo();
    }
}

void agregarAparicionJefe(float x, float z)
{
    if (nApar >= MAX_APARICIONES_JEFE)
        return;
    aparX[nApar] = x;
    aparZ[nApar] = z;
    nApar++;
}

void agregarCuraJefe(float x, float z)
{
    if (nCuras >= MAX_CURAS_JEFE)
        return;
    curaX[nCuras] = x;
    curaZ[nCuras] = z;
    nCuras++;
}

int jefePresente(void)
{
    return presente && !derrotado;
}

int jefeDerrotado(void)
{
    return presente && derrotado;
}

int jefeOscuridad(void)
{
    return jefePresente() && fase == FASE_OSCURIDAD;
}

int jefeEscudo(void)
{
    return jefePresente() && escudo;
}

FaseJefe jefeFase(void)
{
    return fase;
}

float jefeVidaFraccion(void)
{
    return vida / (float)JEFE_VIDA;
}

int expresionJefe(void)
{
    return expresionActual;
}

const char *nombreExpresionJefe(void)
{
    static const char *nombres[4] = {"NEUTRAL", "FELIZ", "TRISTE", "ENOJADO"};
    return nombres[expresionActual];
}

const char *nombreFaseJefe(void)
{
    switch (fase)
    {
    case FASE_RAYOS:
        return "FASE 1: RAYOS";
    case FASE_OSCURIDAD:
        return "FASE 2: OSCURIDAD";
    case FASE_INVOCACION:
        return escudo ? "FASE 3: INVOCACIÓN (ESCUDO ACTIVO)" : "FASE 3: INVOCACIÓN (¡ESCUDO CAÍDO!)";
    case FASE_FURIA:
        return "FASE 4: FURIA";
    default:
        return "";
    }
}

void posicionJefe(float *x, float *y, float *z, float *a)
{
    *x = jx;
    *y = jy;
    *z = jz;
    *a = angulo;
}

void fijarExpresionManual(int e)
{
    expresionManual = e;
}

static void golpearJugador(int danio)
{
    danarJugador(danio);
    tiempoAlegria = 1.2f;
}

static void soltarCuras(void)
{
    int i;
    for (i = 0; i < nCuras; i += 2)
        agregarBotiquin(BOTIQUIN_GRANDE, curaX[i], curaZ[i]);
}

static void invocar(int zombies, int imps)
{
    int i, k = (int)(aleatorio() * 8);
    if (nApar == 0)
        return;
    for (i = 0; i < zombies + imps; i++, k++)
    {
        if (enemigosVivos() >= LIMITE_ESBIRROS)
            break;
        agregarEnemigo(i < zombies ? ET_ZOMBIE : ET_IMP, aparX[k % nApar], aparZ[k % nApar]);
        obtenerEnemigo(enemigosTotales() - 1)->estado = E_PERSEGUIR;
    }
    tiempoInvocando = 1.5f;
}

static void cambiarFase(FaseJefe nueva)
{
    fase = nueva;
    rayo = RAYO_NADA;
    embistiendo = 0;
    relojAtaque = 2.5f;
    soltarCuras();
    switch (nueva)
    {
    case FASE_OSCURIDAD:
        mostrarMensaje("Las luces se apagan... enciende la luz de tu arma [F]");
        relojInvocar = 10.0f;
        break;
    case FASE_INVOCACION:
        mostrarMensaje("¡Invoca a sus esbirros! Su escudo cae cuando no queda ninguno");
        escudo = 1;
        oleada = 1;
        invocar(4, 2);
        break;
    case FASE_FURIA:
        mostrarMensaje("¡FURIA! Usa todos sus ataques");
        escudo = 0;
        relojInvocar = 8.0f;
        break;
    default:
        break;
    }
}

static float anguloHacia(float x, float z)
{
    return atan2f(x - jx, z - jz);
}

static float diferenciaAngulo(float a, float b)
{
    float d = a - b;
    while (d > PI)
        d -= 2 * PI;
    while (d < -PI)
        d += 2 * PI;
    return d;
}

static void girarHacia(float objetivo, float velocidad, float dt)
{
    float d = diferenciaAngulo(objetivo, angulo), paso = velocidad * dt;
    if (d > paso)
        d = paso;
    if (d < -paso)
        d = -paso;
    angulo += d;
}

static int jefeVeJugador(void)
{
    float dist = hypotf(px - jx, pz - jz);
    if (jugadorInvisible() || jugadorEnOscuridadTotal())
        return 0;
    if (jugadorOculto() && dist > 4.0f)
        return 0;
    return lineaDeVista(jx, jz, px, pz);
}

static void moverJefe(float dt, float distanciaDeseada, float velocidad)
{
    float dx = px - jx, dz = pz - jz, d = sqrtf(dx * dx + dz * dz) + 1e-4f, mv = 0;
    if (d > distanciaDeseada + 1.0f)
        mv = 1;
    else if (d < distanciaDeseada - 1.0f)
        mv = -0.6f;
    jx += (dx / d * mv + (-dz / d) * 0.35f * sinf(reloj * 0.7f)) * velocidad * dt;
    jz += (dz / d * mv + (dx / d) * 0.35f * sinf(reloj * 0.7f)) * velocidad * dt;
    colisionBordes(&jx, &jz, RADIO_JEFE);
}

static void actualizarRayo(float dt)
{
    float ox, oz, dx, dz, vx, vz, t, perp, velocidadGiro = fase == FASE_FURIA ? 0.95f : 0.5f;
    if (rayo == RAYO_NADA)
        return;
    rayoTiempo -= dt;
    ox = jx + sinf(angulo) * 0.6f;
    oz = jz + cosf(angulo) * 0.6f;
    if (rayo == RAYO_CARGA)
    {
        rayoAngulo = anguloHacia(px, pz);
        rayoLargo = rayoPared(ox, oz, sinf(rayoAngulo), cosf(rayoAngulo), 40.0f, NULL, NULL);
        if (rayoTiempo <= 0)
        {
            rayo = RAYO_DISPARO;
            rayoTiempo = fase == FASE_FURIA ? 2.4f : 2.0f;
            rayoAngulo += (aleatorio() < 0.5f ? -1 : 1) * 0.35f;
        }
        return;
    }
    {
        float d = diferenciaAngulo(anguloHacia(px, pz), rayoAngulo), paso = velocidadGiro * dt;
        if (d > paso)
            d = paso;
        if (d < -paso)
            d = -paso;
        rayoAngulo += d;
    }
    dx = sinf(rayoAngulo);
    dz = cosf(rayoAngulo);
    rayoLargo = rayoPared(ox, oz, dx, dz, 40.0f, NULL, NULL);
    vx = px - ox;
    vz = pz - oz;
    t = vx * dx + vz * dz;
    perp = fabsf(vx * dz - vz * dx);
    if (t > 0 && t < rayoLargo && perp < 0.55f)
    {
        danioAcumulado += 32.0f * dt;
        if (danioAcumulado >= 1.0f)
        {
            golpearJugador((int)danioAcumulado);
            danioAcumulado -= (int)danioAcumulado;
        }
    }
    if (rayoTiempo <= 0)
        rayo = RAYO_NADA;
}

static void lanzarOrbes(int cantidad, float abanico)
{
    float boca[3], base = anguloHacia(px, pz);
    int i, k;
    bocaMundo(boca);
    for (k = 0; k < cantidad; k++)
    {
        float a = base + (cantidad > 1 ? (k / (float)(cantidad - 1) - 0.5f) * abanico : 0);
        for (i = 0; i < MAX_ORBES && orbes[i].activo; i++)
            ;
        if (i == MAX_ORBES)
            return;
        orbes[i].activo = 1;
        orbes[i].x = boca[0];
        orbes[i].y = ALTURA_OJO - 0.15f;
        orbes[i].z = boca[2];
        orbes[i].dx = sinf(a);
        orbes[i].dz = cosf(a);
        orbes[i].vida = 6.0f;
    }
}

static void lanzarBombas(int cantidad)
{
    int i, k, intentos;
    for (k = 0; k < cantidad; k++)
    {
        float x = px, z = pz;
        for (i = 0; i < MAX_BOMBAS && bombas[i].activa; i++)
            ;
        if (i == MAX_BOMBAS)
            return;
        for (intentos = 0; k > 0 && intentos < 10; intentos++)
        {
            x = px + (aleatorio() - 0.5f) * 9.0f;
            z = pz + (aleatorio() - 0.5f) * 9.0f;
            if (!esPared(celdaDe(x), celdaDe(z)))
                break;
        }
        if (esPared(celdaDe(x), celdaDe(z)))
            continue;
        bombas[i].activa = 1;
        bombas[i].x = x;
        bombas[i].z = z;
        bombas[i].t = 1.6f + k * 0.15f;
    }
}

static void lanzarOnda(void)
{
    int i, k;
    for (i = 0; i < MAX_ONDAS && ondas[i].activa; i++)
        ;
    if (i == MAX_ONDAS)
        return;
    ondas[i].activa = 1;
    ondas[i].golpeo = 0;
    ondas[i].x = jx;
    ondas[i].z = jz;
    ondas[i].radio = RADIO_JEFE;
    for (k = 0; k < 3; k++)
        ondas[i].hueco[k] = aleatorio() * 2 * PI;
}

static void iniciarAtaque(Ataque a)
{
    switch (a)
    {
    case ATQ_RAYO:
        rayo = RAYO_CARGA;
        rayoTiempo = fase == FASE_FURIA ? 0.7f : 1.1f;
        tiempoAtacando = rayoTiempo + 2.0f;
        break;
    case ATQ_ORBES:
        lanzarOrbes(fase == FASE_FURIA ? 7 : 5, fase == FASE_FURIA ? 1.4f : 0.9f);
        tiempoAtacando = 0.8f;
        break;
    case ATQ_EMBESTIDA:
        embistiendo = 1;
        embestidaT = 0.8f;
        golpeEmbestida = 0;
        tiempoAtacando = 2.0f;
        mostrarMensaje("¡Va a embestirte!");
        break;
    case ATQ_ONDA:
        lanzarOnda();
        tiempoAtacando = 0.8f;
        break;
    case ATQ_BOMBAS:
        lanzarBombas(fase == FASE_FURIA ? 6 : 4);
        tiempoAtacando = 0.8f;
        break;
    }
}

static void elegirAtaque(void)
{
    static const Ataque f1[] = {ATQ_RAYO, ATQ_ORBES, ATQ_EMBESTIDA};
    static const Ataque f2[] = {ATQ_RAYO, ATQ_ONDA, ATQ_ORBES};
    static const Ataque f3[] = {ATQ_ORBES, ATQ_BOMBAS, ATQ_RAYO, ATQ_ONDA};
    static const Ataque f4[] = {ATQ_RAYO, ATQ_ORBES, ATQ_EMBESTIDA, ATQ_ONDA, ATQ_BOMBAS};
    const Ataque *lista;
    int n, intento;
    float intervalo;
    switch (fase)
    {
    case FASE_RAYOS:
        lista = f1;
        n = 3;
        intervalo = 3.2f;
        break;
    case FASE_OSCURIDAD:
        lista = f2;
        n = 3;
        intervalo = 4.5f;
        break;
    case FASE_INVOCACION:
        lista = f3;
        n = 4;
        intervalo = 4.0f;
        break;
    default:
        lista = f4;
        n = 5;
        intervalo = 2.2f;
        break;
    }
    for (intento = 0; intento < 6; intento++)
    {
        Ataque a = lista[(int)(aleatorio() * n) % n];
        if (a != ATQ_ONDA && !jefeVeJugador())
            continue;
        iniciarAtaque(a);
        relojAtaque = intervalo + aleatorio();
        return;
    }
    relojAtaque = 0.5f;
}

static void actualizarEmbestida(float dt)
{
    if (embistiendo == 1)
    {
        embestidaT -= dt;
        jy += sinf(reloj * 60.0f) * 0.04f;
        girarHacia(anguloHacia(px, pz), 3.0f, dt);
        if (embestidaT <= 0)
        {
            float a = anguloHacia(px, pz);
            embistiendo = 2;
            embestidaT = 1.1f;
            embestidaDx = sinf(a);
            embestidaDz = cosf(a);
        }
    }
    else if (embistiendo == 2)
    {
        float ax = jx, az = jz;
        embestidaT -= dt;
        jx += embestidaDx * 12.0f * dt;
        jz += embestidaDz * 12.0f * dt;
        colisionBordes(&jx, &jz, RADIO_JEFE);
        angulo = atan2f(embestidaDx, embestidaDz);
        if (!golpeEmbestida && hypotf(px - jx, pz - jz) < RADIO_JEFE + RADIO_JUGADOR + 0.3f)
        {
            golpearJugador(30);
            golpeEmbestida = 1;
            px += embestidaDx * 1.5f;
            pz += embestidaDz * 1.5f;
            colisionBordes(&px, &pz, RADIO_JUGADOR);
        }
        if (embestidaT <= 0 || hypotf(jx - ax, jz - az) < 12.0f * dt * 0.3f)
        {
            embistiendo = 0;
            crearEfecto(EF_HUMO, jx + embestidaDx * RADIO_JEFE, 1.0f, jz + embestidaDz * RADIO_JEFE);
        }
    }
}

static void actualizarProyectiles(float dt)
{
    int i;
    for (i = 0; i < MAX_ORBES; i++)
    {
        Orbe *o = &orbes[i];
        if (!o->activo)
            continue;
        o->x += o->dx * 7.0f * dt;
        o->z += o->dz * 7.0f * dt;
        o->vida -= dt;
        if (o->vida <= 0 || esPared(celdaDe(o->x), celdaDe(o->z)))
        {
            o->activo = 0;
            continue;
        }
        if (hypotf(o->x - px, o->z - pz) < RADIO_JUGADOR + 0.3f)
        {
            golpearJugador(12);
            o->activo = 0;
        }
    }
    for (i = 0; i < MAX_BOMBAS; i++)
    {
        Bomba *b = &bombas[i];
        if (!b->activa)
            continue;
        b->t -= dt;
        if (b->t <= 0)
        {
            b->activa = 0;
            crearEfecto(EF_HUMO, b->x, 0.4f, b->z);
            crearEfecto(EF_HUMO, b->x + 0.4f, 0.8f, b->z - 0.3f);
            crearEfecto(EF_HUMO, b->x - 0.3f, 0.6f, b->z + 0.4f);
            if (hypotf(b->x - px, b->z - pz) < 1.7f)
                golpearJugador(25);
        }
    }
    for (i = 0; i < MAX_ONDAS; i++)
    {
        Onda *o = &ondas[i];
        float d;
        if (!o->activa)
            continue;
        o->radio += 6.5f * dt;
        if (o->radio > 40.0f)
        {
            o->activa = 0;
            continue;
        }
        d = hypotf(px - o->x, pz - o->z);
        if (!o->golpeo && fabsf(d - o->radio) < 0.4f && !enHueco(o, atan2f(px - o->x, pz - o->z)))
        {
            golpearJugador(20);
            o->golpeo = 1;
        }
    }
}

static int expresionFase(void)
{
    switch (fase)
    {
    case FASE_RAYOS:
        return EXP_NEUTRAL;
    case FASE_OSCURIDAD:
        return EXP_ENOJADO;
    case FASE_INVOCACION:
        return EXP_FELIZ;
    default:
        return EXP_TRISTE;
    }
}

static void actualizarExpresion(float dt)
{
    int e, objetivo = expresionFase();
    (void)dt;
    if (expresionManual >= 0)
        objetivo = expresionManual;
    expresionActual = objetivo;
    for (e = 0; e < 4; e++)
        pesos[e] = pesosObjetivo[e] = e == objetivo ? 1.0f : 0.0f;
    mezclarExpresiones();
    generarCraneo();
}

static void bajarReloj(float *r, float dt)
{
    if (*r > 0)
        *r -= dt;
}

static void invocacionPeriodica(float dt, int zombies, int imps, float cada)
{
    relojInvocar -= dt;
    if (relojInvocar <= 0)
    {
        invocar(zombies, imps);
        relojInvocar = cada;
    }
}

void actualizarJefe(float dt)
{
    float dist;
    if (!presente || !cargado)
        return;
    reloj += dt;
    actualizarProyectiles(dt);
    if (derrotado)
        return;
    bajarReloj(&golpeado, dt);
    bajarReloj(&tiempoDolor, dt);
    bajarReloj(&tiempoAlegria, dt);
    bajarReloj(&tiempoAtacando, dt);
    bajarReloj(&tiempoInvocando, dt);
    jy = ALTURA_JEFE + 0.15f * sinf(reloj * 1.6f);
    actualizarExpresion(dt);

    if (fase == FASE_MUERTE)
    {
        relojMuerte -= dt;
        jy -= (2.5f - relojMuerte) * 0.3f;
        angulo += dt * 2.0f;
        if (aleatorio() < dt * 10)
            crearEfecto(EF_HUMO, jx + (aleatorio() - 0.5f) * 2.4f, jy + (aleatorio() - 0.5f) * 2.0f, jz + (aleatorio() - 0.5f) * 2.4f);
        if (relojMuerte <= 0)
            derrotado = 1;
        return;
    }

    dist = hypotf(px - jx, pz - jz);
    if (embistiendo)
    {
        actualizarEmbestida(dt);
        return;
    }
    if (rayo == RAYO_DISPARO)
        girarHacia(rayoAngulo, 1.2f, dt);
    else if (jefeVeJugador() || fase != FASE_OSCURIDAD)
        girarHacia(anguloHacia(px, pz), fase == FASE_FURIA ? 1.4f : 0.9f, dt);

    bajarReloj(&relojGolpe, dt);
    relojAtaque -= dt;
    if (rayo == RAYO_NADA && relojAtaque <= 0)
        elegirAtaque();
    actualizarRayo(dt);

    switch (fase)
    {
    case FASE_RAYOS:
        moverJefe(dt, 8.0f, 1.6f);
        invocacionPeriodica(dt, 2, 0, 20.0f);
        if (vida < JEFE_VIDA * 3 / 4)
            cambiarFase(FASE_OSCURIDAD);
        break;
    case FASE_OSCURIDAD:
        if (jefeVeJugador())
            moverJefe(dt, 1.5f, 2.3f);
        if (dist < 2.4f && relojGolpe <= 0 && jefeVeJugador())
        {
            golpearJugador(20);
            relojGolpe = 2.0f;
            mostrarMensaje("¡Te muerde en la oscuridad!");
        }
        invocacionPeriodica(dt, 2, 0, 18.0f);
        if (vida < JEFE_VIDA / 2)
            cambiarFase(FASE_INVOCACION);
        break;
    case FASE_INVOCACION:
        moverJefe(dt, 9.0f, 1.4f);
        if (escudo && enemigosVivos() == 0)
        {
            escudo = 0;
            relojEscudo = 8.0f;
            mostrarMensaje("¡Su escudo cayó! ¡Atácalo ahora!");
        }
        else if (!escudo)
        {
            relojEscudo -= dt;
            if (relojEscudo <= 0)
            {
                escudo = 1;
                oleada++;
                invocar(3, 2 + (oleada > 2));
                mostrarMensaje("Vuelve a levantar su escudo e invoca más esbirros");
            }
        }
        if (vida < JEFE_VIDA / 4)
            cambiarFase(FASE_FURIA);
        break;
    case FASE_FURIA:
        moverJefe(dt, 6.5f, 2.6f);
        invocacionPeriodica(dt, 2, 2, 12.0f);
        break;
    default:
        break;
    }
}

void lucesJefe(void)
{
    float ojos[2][3];
    int k, n = 0;
    if (!presente || !cargado)
        return;
    for (k = 0; k < MAX_ORBES && n < 6; k++)
        if (orbes[k].activo)
        {
            agregarLuz(orbes[k].x, orbes[k].y, orbes[k].z, 0.5f, 1.0f, 0.3f, 3.0f, 0.9f);
            n++;
        }
    for (k = 0; k < MAX_BOMBAS && n < 10; k++)
        if (bombas[k].activa)
        {
            agregarLuz(bombas[k].x, 0.3f, bombas[k].z, 1.0f, 0.2f, 0.05f, 2.5f, 0.8f);
            n++;
        }
    if (!jefePresente())
        return;
    ojoMundo(468, ojos[0]);
    ojoMundo(473, ojos[1]);
    if (ojosBrillan() && fase != FASE_OSCURIDAD)
        for (k = 0; k < 2; k++)
            agregarLuz(ojos[k][0], ojos[k][1], ojos[k][2], 1.0f, 0.15f, 0.05f, 5.0f, 0.9f);
    if (rayo == RAYO_DISPARO)
        agregarLuz(jx + sinf(rayoAngulo) * rayoLargo, 1.2f, jz + cosf(rayoAngulo) * rayoLargo, 1.0f, 0.2f, 0.1f, 4.0f, 1.8f);
    if (escudo)
        agregarLuz(jx, jy, jz, 0.5f, 0.4f, 1.0f, 6.0f, 1.0f);
}

float rayoJefe(float ox, float oz, float dx, float dz, float maxd)
{
    float vx = jx - ox, vz = jz - oz, t, p2;
    if (!jefePresente() || fase == FASE_MUERTE)
        return maxd;
    t = vx * dx + vz * dz;
    if (t <= 0)
        return maxd;
    p2 = vx * vx + vz * vz - t * t;
    if (p2 > RADIO_JEFE * RADIO_JEFE)
        return maxd;
    t -= sqrtf(RADIO_JEFE * RADIO_JEFE - p2);
    return t < maxd ? t : maxd;
}

void danarJefe(int danio)
{
    float vx, vz, d, espalda;
    if (!jefePresente() || fase == FASE_MUERTE)
        return;
    if (escudo)
    {
        if (aleatorio() < 0.1f)
            mostrarMensaje("Su escudo absorbe el daño. Elimina a los esbirros");
        return;
    }
    vx = jx - px;
    vz = jz - pz;
    d = sqrtf(vx * vx + vz * vz) + 1e-4f;
    espalda = (vx / d) * sinf(angulo) + (vz / d) * cosf(angulo);
    if (espalda > 0.35f)
    {
        danio *= 2;
        tiempoDolor = 0.5f;
        if (aleatorio() < 0.3f)
            mostrarMensaje("¡Golpe por la espalda! Daño doble");
    }
    vida -= danio;
    golpeado = 0.12f;
    if (danio >= 20)
        tiempoDolor = 0.5f;
    if (vida <= 0)
    {
        vida = 0;
        fase = FASE_MUERTE;
        limpiarAtaques();
        escudo = 0;
        relojMuerte = 2.5f;
        mostrarMensaje("EL JEFE SE DESMORONA...");
    }
}

void empujarJugadorJefe(void)
{
    float dx, dz, d, m = RADIO_JUGADOR + RADIO_JEFE * 0.8f;
    if (!jefePresente())
        return;
    dx = px - jx;
    dz = pz - jz;
    d = sqrtf(dx * dx + dz * dz);
    if (d < m && d > 1e-4f)
    {
        px = jx + dx / d * m;
        pz = jz + dz / d * m;
    }
}
