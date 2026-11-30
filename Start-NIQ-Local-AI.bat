@echo off
setlocal
set "NIQ_DIR=%APPDATA%\NIQ STAR CHAIN AI"
set "SERVER=%NIQ_DIR%\runtime\llama-server.exe"
set "MODEL="

if not exist "%SERVER%" (
  echo No encuentro llama-server.exe.
  echo Copialo junto con sus DLL en:
  echo %NIQ_DIR%\runtime
  pause
  exit /b 1
)

for %%F in ("%NIQ_DIR%\models\*.gguf") do (
  if exist "%%~fF" (
    set "MODEL=%%~fF"
    goto :model_found
  )
)

echo No encuentro ningun modelo .gguf en:
echo %NIQ_DIR%\models
pause
exit /b 1

:model_found
echo Iniciando IA LOCAL de NIQ STAR CHAIN AI...
echo Modelo: %MODEL%
echo Deja esta ventana abierta mientras uses el plugin.
"%SERVER%" -m "%MODEL%" --host 127.0.0.1 --port 8080 --ctx-size 4096
