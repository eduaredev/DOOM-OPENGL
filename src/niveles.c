#include "niveles.h"

const Nivel niveles[] = {
    {"LOBBY", "Elige una puerta o visita la tienda", SALA_LOBBY, 0.50f, 0.0f, 2, 0, 1, 0,
        {{0.55f, 0.52f, 0.48f}, {0.48f, 0.50f, 0.52f}, {0.60f, 0.55f, 0.45f}},
        {0.42f, 0.36f, 0.30f}, {0.35f, 0.30f, 0.25f}, {0.30f, 0.30f, 0.34f},
        {"BIENVENIDO A LA ESTACIÓN ARES-7\n\nCompleta las cuatro salas en el orden que quieras.\nEmpiezas con 100 monedas y cada sala te da 25 más.\nEn la TIENDA de la derecha hay curación y un objeto especial.\nLa puerta del fondo lleva al jefe: se abre al completar las cuatro salas.\n\n[1] Pistola  [2] Mano  [3] Metralleta  [V] Invisibilidad  [M] Mapa\n[C] Ralentizar (solo contra el jefe)", NULL},
        {
            "####1###2###3###4####",
            "#...................#",
            "#.L.......?.......L.#",
            "#...................#",
            "#....#.........#....#",
            "#....#....P....#..T.#",
            "#....#.........#....#",
            "#...................#",
            "#.L...............L.#",
            "#...................#",
            "##########J##########",
            NULL
        }},
    {"SALA 1: LA ARENA", "Elimina a todos los enemigos para abrir la salida", SALA_COMBATE, 0.22f, 0.0f, 2, 0, 1, 1,
        {{110 / 255.0f, 60 / 255.0f, 50 / 255.0f}, {70 / 255.0f, 95 / 255.0f, 60 / 255.0f}, {90 / 255.0f, 90 / 255.0f, 100 / 255.0f}},
        {0.36f, 0.30f, 0.24f}, {0.27f, 0.23f, 0.18f}, {0.19f, 0.19f, 0.22f},
        {NULL},
        {
            "#########X########",
            "#L..............L#",
            "#.......Z......s.#",
            "#.I..##....##....#",
            "#...Z##....##.Z..#",
            "#................#",
            "#..####....b.###.#",
            "#.....bb......I..#",
            "#C....b.........C#",
            "#.....####.......#",
            "#..........##....#",
            "#.##.......##.##.#",
            "#.##.Z.......b##.#",
            "#.............Z..#",
            "#....##..P.......#",
            "#.m..##..........#",
            "#L..............L#",
            "##################",
            NULL
        }},
    {"SALA 2: LOS ALTARES", "Recupera las llaves y resuelve el acertijo", SALA_LLAVES, 0.62f, 0.0f, 2, 0, 1, 1,
        {{110 / 255.0f, 60 / 255.0f, 50 / 255.0f}, {70 / 255.0f, 95 / 255.0f, 60 / 255.0f}, {90 / 255.0f, 90 / 255.0f, 100 / 255.0f}},
        {0.36f, 0.30f, 0.24f}, {0.27f, 0.23f, 0.18f}, {0.19f, 0.19f, 0.22f},
        {"LOS TRES ALTARES\n\nLa roja duerme en medio de sus hermanas.\nLa azul descansa donde se oculta el sol.\nLa amarilla toma el lugar que sobra.\n\n(Mirando a los altares, el sol se oculta a tu izquierda)", "LAS LLAVES PERDIDAS\n\nLa llave ROJA está al fondo del pasillo de picos: avanza con la ola.\nLa llave AZUL la carga el guardián. Derrótalo.\nLa llave AMARILLA está tras unas rejas: busca la palanca.\n\nUsa la MANO [2] para agarrar y colocar las llaves.\nSi los altares rechazan tu ofrenda, los muertos despiertan.", NULL},
        {
            "#########X########",
            "#L..............L#",
            "#......p.p.p.....#",
            "#................#",
            "#.z......?.....z.#",
            "#................#",
            "#####..####..#####",
            "#...#........#...#",
            "#.k.#...###..#.w.#",
            "#...#........#...#",
            "#..Z.........##D##",
            "#........G.......#",
            "#######.......m..#",
            "#uyyyyy.....Z....#",
            "#######..........#",
            "#........P.?...Z.#",
            "#L..............L#",
            "##################",
            NULL
        }},
    {"SALA 3: EL CÓDIGO", "Descubre el código de tres dígitos", SALA_CODIGO, 0.62f, 0.0f, 2, 0, 1, 1,
        {{110 / 255.0f, 60 / 255.0f, 50 / 255.0f}, {70 / 255.0f, 95 / 255.0f, 60 / 255.0f}, {90 / 255.0f, 90 / 255.0f, 100 / 255.0f}},
        {0.36f, 0.30f, 0.24f}, {0.27f, 0.23f, 0.18f}, {0.19f, 0.19f, 0.22f},
        {"PRIMER DÍGITO\n\n¿Cuántas lámparas altas iluminan esta sala?", "SEGUNDO DÍGITO\n\n¿Cuántos barriles había en esta sala\ncuando llegaste?", "LA CERRADURA\n\nTres pantallas, tres dígitos.\nUsa la MANO sobre cada pantalla para cambiar su número.\nLas pistas están en las placas de las esquinas.", "TERCER DÍGITO\n\nLa suma de los dos primeros.", NULL},
        {
            "#########X########",
            "#L..............L#",
            "#.?.#...ddd..#.?.#",
            "#...#.......b#...#",
            "#.###....?...###.#",
            "#................#",
            "#.....##..##.....#",
            "#.....#....#.....#",
            "#C..............C#",
            "#.....#....#.....#",
            "#.....##..##.....#",
            "#................#",
            "#.###....b...###.#",
            "#...#........#...#",
            "#.?.#...b....#...#",
            "#........P.......#",
            "#L..............L#",
            "##################",
            NULL
        }},
    {"SALA 4: EL ACECHADOR", "Activa los 3 interruptores y escapa. Algo te sigue...", SALA_OSCURA, 0.02f, 16.0f, 4, 1, 0, 0,
        {{0.52f, 0.50f, 0.46f}, {0.46f, 0.46f, 0.48f}, {0.54f, 0.48f, 0.42f}},
        {0.40f, 0.37f, 0.33f}, {0.34f, 0.31f, 0.28f}, {0.28f, 0.28f, 0.30f},
        {NULL},
        {
            "###############################",
            "#P................#.....#.....#",
            "#.................#o....#.....#",
            "#######..#..#..#..#..#..#..#..#",
            "#.....#.....#........#..#.....#",
            "#.....#.....#........#..#o....#",
            "#..####..##########..#..#..#..#",
            "#..#....m#........#..#..#.....#",
            "#..#...o.#........#..#..#...o.#",
            "#..#..####..#..#..#..#..#..#..#",
            "#.....#k.#..#..#..#..#.....#..#",
            "#o....#..#..#..#.A#..#...o.#..#",
            "#..####..#..#..#..##########..#",
            "#.....#..#..#.......s#...k.#..#",
            "#...o.#.I#..#...o..o.#.....#..#",
            "####..#..#..#..####..#..#..#..#",
            "#.....#.....#..#k.#.....#.....#",
            "#.....#.I...#..#..#.....#.....#",
            "#..##########..#..#######..#..#",
            "#..............#..............#",
            "#..............#..............#",
            "############################X##",
            NULL
        }},
    {"SALA FINAL: EL JEFE", "Derrota a la cabeza. Atácala por la espalda para hacer daño doble", SALA_JEFE, 0.30f, 0.0f, 2, 0, 0, 1,
        {{0.30f, 0.12f, 0.12f}, {0.22f, 0.20f, 0.24f}, {0.35f, 0.18f, 0.15f}},
        {0.25f, 0.18f, 0.18f}, {0.18f, 0.14f, 0.15f}, {0.15f, 0.12f, 0.13f},
        {NULL},
        {
            "######################",
            "#L......Zz..zZ......L#",
            "#....................#",
            "#..m.....B..........m#",
            "#..##............##..#",
            "#..##....L..L....##..#",
            "#....................#",
            "#z..................z#",
            "#.......##..##.......#",
            "#.......##..##.......#",
            "#L..................L#",
            "#....................#",
            "#..##............##..#",
            "#..##............##..#",
            "#....................#",
            "#z.m......P......m..z#",
            "#L..................L#",
            "######################",
            NULL
        }},
};
const int NUM_NIVELES = (int)(sizeof niveles / sizeof niveles[0]);
int nivelActual = 0;
const Nivel *nivel = &niveles[0];
char mapa[MAX_MAPA_H][MAX_MAPA_W + 1];
int mapaW = 0, mapaH = 0;
int completado[8];
int salaTerminada = 0;

void abrirRejas(void);
void copiarMapa(int n);
int celdaDe(float v);
char celda(int cx, int cz);
int esPuerta(char c);
int esPared(int cx, int cz);
int estadoPuerta(char c);
int destinoPuerta(char c);
void colorPuerta(char c, float out[3]);

void abrirRejas(void)
{
    int x, z;
    for (z = 0; z < mapaH; z++)
        for (x = 0; x < mapaW; x++)
            if (mapa[z][x] == 'D')
                mapa[z][x] = '.';
}

void copiarMapa(int n)
{
    nivelActual = n;
    nivel = &niveles[n];
    mapaH = 0;
    mapaW = (int)strlen(nivel->mapa[0]);
    while (mapaH < MAX_MAPA_H && nivel->mapa[mapaH])
    {
        strncpy(mapa[mapaH], nivel->mapa[mapaH], MAX_MAPA_W);
        mapa[mapaH][MAX_MAPA_W] = 0;
        mapaH++;
    }
}

int celdaDe(float v)
{
    return (int)floorf(v / CELDA);
}

char celda(int cx, int cz)
{
    if (cx < 0 || cz < 0 || cx >= mapaW || cz >= mapaH)
        return '#';
    return mapa[cz][cx];
}

int esPuerta(char c)
{
    return c == 'X' || c == 'J' || (c >= '1' && c <= '4');
}

int esPared(int cx, int cz)
{
    char c = celda(cx, cz);
    return c == '#' || c == 'D' || esPuerta(c);
}

int estadoPuerta(char c)
{
    if (c >= '1' && c <= '4')
        return completado[c - '0'] ? 2 : 1;
    if (c == 'X')
        return salaTerminada ? 1 : 0;
    if (c == 'J')
        return (ACCESO_LIBRE_JEFE || (completado[1] && completado[2] && completado[3] && completado[4])) ? 1 : 3;
    return 0;
}

int destinoPuerta(char c)
{
    if (c >= '1' && c <= '4')
        return c - '0';
    if (c == 'J')
        return NIVEL_JEFE;
    return NIVEL_LOBBY;
}

void colorPuerta(char c, float out[3])
{
    static const float colores[5][3] = {
        {1.0f, 0.35f, 0.25f},
        {0.3f, 1.0f, 0.4f},
        {0.35f, 0.55f, 1.0f},
        {0.75f, 0.4f, 1.0f},
        {1.0f, 0.85f, 0.3f}};
    int k = (c >= '1' && c <= '4') ? c - '1' : 4;
    if (c == 'J' && estadoPuerta(c) == 1)
    {
        float b = 0.55f + 0.35f * sinf(tiempoJuego * 4.0f);
        out[0] = b * 1.8f;
        out[1] = b * 0.5f;
        out[2] = b * 0.1f;
        return;
    }
    if (c == 'J')
    {
        float b = 0.35f + 0.15f * sinf(tiempoJuego * 1.5f);
        out[0] = b * 1.6f;
        out[1] = b * 0.15f;
        out[2] = b * 0.1f;
        return;
    }
    out[0] = colores[k][0];
    out[1] = colores[k][1];
    out[2] = colores[k][2];
    if (c == 'X' && !salaTerminada)
    {
        out[0] = 0.9f;
        out[1] = 0.15f;
        out[2] = 0.1f;
    }
    if (estadoPuerta(c) == 2)
        out[0] = out[1] = out[2] = 0.45f;
}
