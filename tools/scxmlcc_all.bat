@echo off
setlocal EnableExtensions
REM STM32CubeIDE pre-build: regenerate all Src/app/**/*.scxml (Gallium profile).
REM SCXMLCC: environment variable, or optional tools\scxmlcc_path.bat (local, gitignored).

set "PROJ=%~dp0.."

if not defined SCXMLCC if exist "%~dp0scxmlcc_path.bat" call "%~dp0scxmlcc_path.bat"
if not defined SCXMLCC goto :need_scxmlcc
if not exist "%SCXMLCC%" goto :missing_scxmlcc

powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0scxmlcc_all.ps1" -ProjRoot "%PROJ%"
exit /b %ERRORLEVEL%

:need_scxmlcc
echo.
echo scxmlcc pre-build: SCXMLCC is not set.
echo   Set the SCXMLCC environment variable to the full path of scxmlcc.exe, e.g.:
echo     set SCXMLCC=C:\path\to\scxmlcc.exe
echo   Optional: copy tools\scxmlcc_path.bat.example to scxmlcc_path.bat and edit the path.
echo   CubeIDE: define SCXMLCC under Project ^> Properties ^> C/C++ Build ^> Environment,
echo   or set a user/system variable if the IDE inherits it.
echo.
exit /b 1

:missing_scxmlcc
echo.
echo scxmlcc pre-build: scxmlcc.exe not found at: %SCXMLCC%
echo   SCXMLCC is set but that path is missing. Fix the path or rebuild scxmlcc.
echo.
exit /b 1
