@echo off
rem Run inside DOSBox-X, with project root mounted as C: and MASM as M:.
c:
cd \
if not exist BUILD md BUILD
if exist BUILD\BUILD.OK del BUILD\BUILD.OK
echo Starting MASM build > BUILD\COMPILE.LOG
if not exist M:\MASM.EXE goto no_masm
if not exist M:\ML.EXE goto no_masm
if not exist M:\LINK.EXE goto no_masm
if not exist M:\DOSXNT.EXE goto no_masm
if exist BUILD\PIXEL.OBJ del BUILD\PIXEL.OBJ
if exist BUILD\PIXEL.EXE del BUILD\PIXEL.EXE
if exist BUILD\PIXEL.OBJ goto bad_output
if exist BUILD\PIXEL.EXE goto bad_output
cd SRC
M:\MASM.EXE PIXEL.ASM,..\BUILD\PIXEL.OBJ,..\BUILD\PIXEL.LST; > ..\BUILD\COMPILE.LOG
if errorlevel 1 goto failed
if not exist ..\BUILD\PIXEL.OBJ goto failed
M:\LINK.EXE ..\BUILD\PIXEL.OBJ,..\BUILD\PIXEL.EXE,NUL; >> ..\BUILD\COMPILE.LOG
if errorlevel 1 goto failed
if not exist ..\BUILD\PIXEL.EXE goto failed
cd \
echo OK > BUILD\BUILD.OK
echo MASM build OK: C:\BUILD\PIXEL.EXE
goto end
:no_masm
echo Incomplete MASM 6.11 tools on drive M:.
echo Required: MASM.EXE ML.EXE LINK.EXE DOSXNT.EXE
echo Incomplete MASM 6.11 tools on drive M: >> BUILD\COMPILE.LOG
goto end
:bad_output
echo Cannot remove old build output. Check file permissions.
echo Cannot remove old build output. >> BUILD\COMPILE.LOG
goto end
:failed
cd \
echo Build failed. See C:\BUILD\COMPILE.LOG
type BUILD\COMPILE.LOG
:end
cd \
