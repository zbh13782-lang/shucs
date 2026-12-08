@echo off
rem Run inside DOSBox-X. Rebuild when the compiler is available.
c:
cd \
if not exist M:\MASM.EXE goto executable
call WINDOWS\BUILD.BAT
if not exist BUILD\BUILD.OK goto build_failed
:executable
if not exist BUILD\PIXEL.EXE goto no_program
if not exist DATA md DATA
cd DATA
..\BUILD\PIXEL.EXE
cd \
goto end
:build_failed
echo The build failed. An older executable will not be launched.
pause
goto end
:no_program
echo PIXEL.EXE is missing. Use the Windows ZIP or configure MASM to build.
pause
:end
