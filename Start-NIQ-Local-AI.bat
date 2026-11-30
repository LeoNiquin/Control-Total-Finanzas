@echo off
title NIQ STAR CHAIN AI - Instalador de IA local
echo Iniciando instalacion y arranque de la IA local...
echo La primera vez se descargara un modelo de aproximadamente 986 MB.
echo.
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Install-NIQ-Local-AI.ps1"
if errorlevel 1 (
  echo.
  echo No se pudo completar la instalacion o iniciar la IA local.
  pause
)
