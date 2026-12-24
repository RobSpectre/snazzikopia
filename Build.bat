@echo off
setlocal
cd /d "%~dp0"
if not defined UE_ROOT set "UE_ROOT=%ProgramFiles%\Epic Games\UE_5.5"
set "BUNDLED=%UE_ROOT%\Engine\Binaries\ThirdParty\Python3\Win64\python.exe"
if exist "%BUNDLED%" (
  "%BUNDLED%" tools\native.py %*
) else (
  py -3 tools\native.py %*
)
exit /b %errorlevel%
