@echo off
setlocal
set "readvars=%~dp0ReadVarsESO.exe"
if not exist "%readvars%" set "readvars=%~dp0PostProcess\ReadVarsESO.exe"
if exist eplusout.inp (
  "%readvars%" eplusout.inp
) else (
  "%readvars%"
)
exit /b %errorlevel%
