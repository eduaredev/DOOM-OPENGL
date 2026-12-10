# DOOM OpenGL
 
Juego de disparos en primera persona al estilo del DOOM clásico, hecho en **lenguaje C** con **OpenGL** y **freeglut**.
 
Graficación por Computadora
 
![Vista general del juego](doc/img/collage_readme.png)
 
## Objetivo
 
El objetivo del proyecto es aplicar los conceptos de graficación por computadora en un juego completo. Incluye:
 
- modelado 3D;
- transformaciones;
- proyecciones;
- iluminación;
- texturas;
- animación.
 
Todo se dibuja directamente con OpenGL, sin motores gráficos.
 
**En el juego**, eres enviado a la estación minera ARES-7, en la luna Endor, en el año 2077. Debes completar cuatro salas, cada una con un reto distinto. Al final te enfrentas al jefe final: una cabeza 3D construida a partir de una malla facial real.
 
## Características
 
**Salas**
- **Lobby:** desde aquí se elige qué sala jugar. Tiene una tienda que vende metralleta, invisibilidad, armadura y curación.
- **Sala 1, La Arena:** elimina a todos los enemigos.
- **Sala 2, Los Altares:** recupera tres llaves y colócalas en el orden correcto.
- **Sala 3, El Código:** descubre una combinación de tres dígitos con pistas del escenario.
- **Sala 4, El Acechador:** laberinto oscuro en el que solo alumbra tu pistola.
- **Sala final:** el jefe tiene 4 fases (rayos, oscuridad, invocación y furia) y una expresión facial distinta en cada una.
 
**Gráficos**
- Malla 3D de una cara (478 puntos y 854 triángulos), con cráneo trasero generado a partir del contorno.
- Cambio entre 4 expresiones faciales: neutral, feliz, triste y enojado.
- Iluminación por vértice con luces puntuales, sombras por línea de vista y una linterna de tipo spotlight.
- Sprites del DOOM clásico (Freedoom) con 8 rotaciones y animación por cuadros.
- Proyección en perspectiva para el mundo 3D y ortográfica para el HUD y el arma.
- Niebla, transparencias, efectos de partículas y explosión de la malla en la animación final.
- Intro y animación final de 30 segundos cada una.
 
**Jugabilidad**
- Armas: pistola, mano, metralleta (que se sobrecalienta) y luz en la pistola.
- Enemigos con búsqueda de caminos (BFS) por el laberinto.
- Habilidades: invisibilidad y ralentizar el tiempo.
- Mapa desplegable, monedas, botiquines y trampas.

## Compilar y ejecutar (Windows)
 
Se necesita MSYS2 con gcc y freeglut. Desde la carpeta del proyecto, ejecuta:
 
```
.\build.bat
```

## Compilar y ejecutar (Mac)

Requisitos
```
brew install cmake freeglut
```
## Instalar XQuartz (https://www.xquartz.org): freeglut en Mac lo necesita para abrir la ventana

## Compilar
```
cmake -S . -B build
cmake --build build
```

## Jugar (desde la carpeta del proyecto, para que encuentre assets/)
```
./bin/Doom
```
