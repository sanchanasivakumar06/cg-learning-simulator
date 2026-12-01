@echo off
setlocal
set "PATH=C:\Program Files\CodeBlocks\MinGW\bin;%PATH%"

if exist bin\ComputerGraphicsLab.exe (
    start "" bin\ComputerGraphicsLab.exe
) else (
    echo bin\ComputerGraphicsLab.exe not found. Running build.bat first...
    call build.bat
    if exist bin\ComputerGraphicsLab.exe (
        start "" bin\ComputerGraphicsLab.exe
    )
)
endlocal
