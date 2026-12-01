@echo off
setlocal
echo Configuring MinGW environment...
set "PATH=C:\Program Files\CodeBlocks\MinGW\bin;%PATH%"

if not exist bin mkdir bin
if not exist bin\Debug mkdir bin\Debug

echo Compiling 3D Polygon Mesh Viewer & Shading Simulator...
g++ -std=c++11 -Wall -I. -Iinclude main.cpp objects.cpp transformations.cpp projections.cpp -Llib -o bin\ComputerGraphicsLab.exe -lfreeglut -lopengl32 -lglu32 -lgdi32 -lwinmm

if %ERRORLEVEL% equ 0 (
    echo [BUILD SUCCESSFUL] Created bin\ComputerGraphicsLab.exe
    if exist bin\libfreeglut.dll (
        copy /y bin\libfreeglut.dll bin\Debug\libfreeglut.dll >nul 2>&1
    )
) else (
    echo [BUILD FAILED]
)
endlocal
