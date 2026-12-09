@echo off
gcc src/main.c src/sprite.c src/niveles.c src/escenario.c src/iluminacion.c src/arma.c src/enemigos.c src/objetos.c src/puzzles.c src/hud.c src/intro.c src/tienda.c src/jefe.c -o bin/Doom.exe -O1 -Wall -std=c99 -Ibin -I C:/msys64/mingw64/include -L C:/msys64/mingw64/lib -lfreeglut -lglu32 -lopengl32 -lgdi32 -lwinmm
if errorlevel 1 exit /b 1
bin\Doom.exe
