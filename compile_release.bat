@echo off
echo ========================================
echo Compilation Release - Application GTK
echo ========================================
echo.

echo Etape 1: Nettoyage des fichiers existants...
if exist projet_tri.exe del projet_tri.exe

echo Etape 2: Compilation avec optimisations...
gcc -O3 -mwindows projet_tri_complet.c -o projet_tri.exe -IC:/msys64/mingw64/include/gtk-3.0 -IC:/msys64/mingw64/include/cairo -IC:/msys64/mingw64/include/pango-1.0 -IC:/msys64/mingw64/include/harfbuzz -IC:/msys64/mingw64/include/gdk-pixbuf-2.0 -IC:/msys64/mingw64/include/atk-1.0 -IC:/msys64/mingw64/include/glib-2.0 -IC:/msys64/mingw64/lib/glib-2.0/include -LC:/msys64/mingw64/lib -lgtk-3 -lgdk-3 -lgdi32 -limm32 -lshell32 -lole32 -Wl,-luuid -lwinmm -ldwmapi -lsetupapi -lcfgmgr32 -lz -lpangowin32-1.0 -lpangocairo-1.0 -lpango-1.0 -lharfbuzz -latk-1.0 -lcairo-gobject -lcairo -lgdk_pixbuf-2.0 -lgio-2.0 -lgobject-2.0 -lglib-2.0 -lintl -lm

if %errorlevel% neq 0 (
    echo.
    echo ERREUR: La compilation a echoue!
    pause
    exit /b 1
)

echo.
echo Etape 3: Verification de l'executable...
if exist projet_tri.exe (
    echo SUCCESS: projet_tri.exe cree avec succes!
    dir projet_tri.exe
) else (
    echo ERREUR: projet_tri.exe n'a pas ete cree!
    pause
    exit /b 1
)

echo.
echo Compilation terminee avec succes!
pause
