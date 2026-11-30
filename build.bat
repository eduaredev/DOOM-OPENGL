@echo off
gcc src/main.c src/sprite.c src/escenario.c src/arma.c src/enemigos.c src/objetos.c -o bin/Doom.exe -O1 -Wall -std=c99 -Ibin -I C:/msys64/mingw64/include -L C:/msys64/mingw64/lib -lfreeglut -lglu32 -lopengl32 -lgdi32 -lwinmm
if errorlevel 1 exit /b 1
bin\Doom.exe
