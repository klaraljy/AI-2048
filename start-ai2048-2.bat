@echo off
cd /d "%~dp0"
title AI-2048-2
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\launch-ai2048-2.ps1"
if errorlevel 1 (
  echo.
  echo AI-2048-2 launcher failed.
  pause
)
