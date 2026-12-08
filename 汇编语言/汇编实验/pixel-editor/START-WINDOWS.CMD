@echo off
setlocal EnableExtensions DisableDelayedExpansion
rem This file runs in Windows CMD. WINDOWS\*.BAT run inside DOSBox-X.
set "PIXEL_ROOT=%~dp0"
set "PIXEL_ENTRY=C:\WINDOWS\RUN.BAT"
if "%~1"=="" goto options_ok
if /i "%~1"=="run" goto options_ok
if /i "%~1"=="build" goto choose_build
if /i "%~1"=="preview" goto choose_preview
echo Usage: START-WINDOWS.CMD [run^|build^|preview]
exit /b 2
:choose_build
set "PIXEL_ENTRY=C:\WINDOWS\BUILD.BAT"
goto options_ok
:choose_preview
set "PIXEL_ENTRY=C:\WINDOWS\PREVIEW.BAT"
:options_ok
if defined PIXEL_DOSBOX goto check_emulator
if exist "%~dp0DOSBox-X\dosbox-x.exe" set "PIXEL_DOSBOX=%~dp0DOSBox-X\dosbox-x.exe"
if defined PIXEL_DOSBOX goto check_emulator
for %%E in (dosbox-x.exe) do set "PIXEL_DOSBOX=%%~$PATH:E"
if defined PIXEL_DOSBOX goto check_emulator
if exist "%ProgramFiles%\DOSBox-X\dosbox-x.exe" set "PIXEL_DOSBOX=%ProgramFiles%\DOSBox-X\dosbox-x.exe"
if defined PIXEL_DOSBOX goto check_emulator
if exist "%ProgramFiles(x86)%\DOSBox-X\dosbox-x.exe" set "PIXEL_DOSBOX=%ProgramFiles(x86)%\DOSBox-X\dosbox-x.exe"
:check_emulator
if not defined PIXEL_DOSBOX goto no_emulator
if not exist "%PIXEL_DOSBOX%" goto no_emulator
if not defined PIXEL_MASM_DIR if exist "%~dp0tools\masm\MASM.EXE" set "PIXEL_MASM_DIR=%~dp0tools\masm"
if defined PIXEL_MASM_DIR goto check_compiler
if /i "%~1"=="build" goto no_compiler
if /i "%~1"=="preview" goto no_compiler
goto compiler_ok
:check_compiler
for %%T in (MASM.EXE ML.EXE LINK.EXE DOSXNT.EXE) do if not exist "%PIXEL_MASM_DIR%\%%T" goto bad_compiler
:compiler_ok
set "PIXEL_CFG=%TEMP%\pixelstudio-%RANDOM%-%RANDOM%.conf"
> "%PIXEL_CFG%" (
    echo [sdl]
    echo output=surface
    echo fullscreen=false
    echo [render]
    echo aspect=true
    echo [cpu]
    echo core=normal
    echo cycles=fixed 20000
    echo [autoexec]
    echo mount c "%PIXEL_ROOT%."
    if defined PIXEL_MASM_DIR echo mount m "%PIXEL_MASM_DIR%"
    echo path z:\;m:\
    echo c:
    echo call %PIXEL_ENTRY%
    if /i "%~1"=="build" echo pause
    echo exit
)
if errorlevel 1 goto config_failed
"%PIXEL_DOSBOX%" -defaultconf -conf "%PIXEL_CFG%"
set "PIXEL_RESULT=%ERRORLEVEL%"
del "%PIXEL_CFG%" >nul 2>&1
exit /b %PIXEL_RESULT%
:no_emulator
echo DOSBox-X was not found.
echo Install DOSBox-X from https://dosbox-x.com/
echo Or set PIXEL_DOSBOX to the full path of dosbox-x.exe.
echo See WINDOWS\README.md for instructions.
pause
exit /b 1
:config_failed
echo Cannot write the temporary DOSBox configuration.
pause
exit /b 1
:no_compiler
echo Building and previewing need a DOS MASM 6.11 tool directory.
echo Set PIXEL_MASM_DIR and run this command again.
pause
exit /b 1
:bad_compiler
echo PIXEL_MASM_DIR is invalid or the DOS compiler files are incomplete.
echo Required: MASM.EXE ML.EXE LINK.EXE DOSXNT.EXE
echo No older executable has been launched.
pause
exit /b 1
