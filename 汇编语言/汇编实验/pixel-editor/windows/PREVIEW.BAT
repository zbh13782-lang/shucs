@echo off
rem Compile the user's exported DB data into a separate DOS program.
c:
cd \
if not exist M:\MASM.EXE goto no_masm
if not exist M:\ML.EXE goto no_masm
if not exist M:\LINK.EXE goto no_masm
if not exist M:\DOSXNT.EXE goto no_masm
if not exist DATA\SPRITE.INC goto no_export
if not exist BUILD md BUILD
if exist BUILD\DEMO.OBJ del BUILD\DEMO.OBJ
if exist BUILD\DEMO.EXE del BUILD\DEMO.EXE
if exist BUILD\DEMO.OBJ goto bad_output
if exist BUILD\DEMO.EXE goto bad_output
cd DATA
M:\MASM.EXE ..\EXAMPLES\DEMO.ASM,..\BUILD\DEMO.OBJ,..\BUILD\DEMO.LST; > ..\BUILD\PREVIEW.LOG
if errorlevel 1 goto failed
if not exist ..\BUILD\DEMO.OBJ goto failed
M:\LINK.EXE ..\BUILD\DEMO.OBJ,..\BUILD\DEMO.EXE,NUL; >> ..\BUILD\PREVIEW.LOG
if errorlevel 1 goto failed
if not exist ..\BUILD\DEMO.EXE goto failed
..\BUILD\DEMO.EXE
cd \
goto end
:no_masm
echo Preview needs complete MASM 6.11 tools on M:.
echo Set PIXEL_MASM_DIR before starting the launcher.
pause
goto end
:no_export
echo First press E in the editor to export DATA\SPRITE.INC.
pause
goto end
:failed
cd \
echo Preview build failed. See BUILD\PREVIEW.LOG
type BUILD\PREVIEW.LOG
pause
:bad_output
echo Preview not started. Check build output and compiler files.
:end
cd \
