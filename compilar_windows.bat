@echo off
cd /d "%~dp0"
cmake -B build -G "Visual Studio 17 2022" -A x64 || goto error
cmake --build build --config Release || goto error
echo.
echo LISTO: build\ADM_artefacts\Release\VST3
pause
exit /b 0
:error
echo Fallo la compilacion.
pause
