@echo off

set COMPILER_FLAGS=-Oi -Zi -FC -WX -W4 -wd4189 -wd4996 -wd4101 -wd4100 -wd4456 -wd4090 -nologo

REM set LINKER_FLAGS=shell32.lib user32.lib raylib.lib gdi32.lib opengl32.lib winmm.lib
set LINKER_FLAGS=gdi32.lib msvcrt.lib raylib.lib winmm.lib user32.lib shell32.lib
REM set LINKER_FLAGS=user32.lib	gdi32.lib ole32.lib comdlg32.lib

IF NOT EXIST ..\build mkdir ..\build
pushd ..\build

REM cl -Oi -W4 -WX -wd4100 -wd4456 -wd4996 -wd4189 -wd4101 -Zi -FC -nologo -I..\code\raylib\include ..\code\emulator.c %LINKER_FLAGS% /link -libpath:..\code\raylib\lib -NODEFAULTLIB:libcmt
REM cl -Zi -FC -nologo -Ic:\raylib\raylib\src ..\code\chip8.cpp %LINKER_FLAGS% /link -libpath:c:\raylib\raylib\src\libraylib.a -NODEFAULTLIB:libcmt
REM cl -Oi -W4 -WX -wd4100 -wd4456 -wd4996 -wd4189 -Zi -FC -nologo -I..\code\raylib\include ..\code\chip8.cpp %LINKER_FLAGS% /link -libpath:..\code\raylib\lib -NODEFAULTLIB:libcmt
REM cl -Zi ..\code\chip8.cpp nologo
REM cl -Oi -W4 -WX -wd4100 -wd4456 -wd4996 -wd4189 -wd4101 -wd4201 -wd4505 -Zi -FC -nologo ..\code\win32_emulator.cpp %LINKER_FLAGS% /link
cl %COMPILER_FLAGS% ..\code\chip8_raylib.c %LINKER_FLAGS% -I..\code\raylib\include /link /libpath:..\code\raylib\lib /NODEFAULTLIB:libcmt /NODEFAULTLIB:msvcrtd

popd
