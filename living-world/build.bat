@echo off
REM ============================================================
REM  Living World - direct MSVC build (no CMake required)
REM  Compiles raylib 5.5 from the vendored shallow clone in
REM  .tools/raylib-src, then the three game sources, and links
REM  two console-subsystem executables into build/:
REM    living-world.exe  - the game
REM    probe.exe         - headless connectivity/movement check
REM ============================================================
setlocal enabledelayedexpansion
set "ROOT=%~dp0"
set "BUILD=%ROOT%build"
set "RSRC=%ROOT%.tools\raylib-src\src"
set "INC=%ROOT%include_raylib"

call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
if errorlevel 1 (
  echo ERROR: vcvars64.bat not found. Install VS 2022 Community with "Desktop development with C++".
  exit /b 1
)

if not exist "%BUILD%" mkdir "%BUILD%"
if not exist "%INC%\raylib.h" xcopy /E /I /Y /Q "%RSRC%" "%INC%" >nul

set "CFLAGS=/nologo /c /O2 /std:c11 /W0"
set "DEFS=/DPLATFORM_DESKTOP /DGRAPHICS_API_OPENGL_33 /DSUPPORT_MODULE_RAUDIO"
set "INCS=/I"%RSRC%" /I"%RSRC%\external\glfw\include" /I"%INC%""

pushd "%BUILD%"

echo [1/4] raylib
for %%f in (raudio.c rcore.c rglfw.c rmodels.c rshapes.c rtext.c rtextures.c utils.c) do (
  cl %CFLAGS% %DEFS% %INCS% /Fo:ray_%%f.obj "%RSRC%\%%f" || goto :fail
)

echo [2/4] game sources
REM LW_ASSET_ROOT is expanded inside a string literal, so the path is passed
REM with forward slashes (matching what CMakeLists.txt generates) to avoid
REM MSVC C4129 warnings about unescaped '\\W' / '\\l' sequences.
cl /nologo /c /O2 /EHsc /std:c++17 /I"%INC%" /I"%ROOT%src" /DLW_ASSET_ROOT="\"%ROOT:\=\\%assets\"" /Fo:game_world.obj "%ROOT%src\world.cpp"   || goto :fail
cl /nologo /c /O2 /EHsc /std:c++17 /I"%INC%" /I"%ROOT%src" /DLW_ASSET_ROOT="\"%ROOT:\=\\%assets\"" /Fo:game_sim.obj   "%ROOT%src\simulation.cpp" || goto :fail
cl /nologo /c /O2 /EHsc /std:c++17 /I"%INC%" /I"%ROOT%src" /DLW_ASSET_ROOT="\"%ROOT:\=\\%assets\"" /Fo:game_main.obj  "%ROOT%src\main.cpp"  || goto :fail

echo [3/4] link
REM rcore.c already pulls in rlgl + glad via rcore_desktop_glfw.c,
REM so no separate rlgl translation unit is linked.
link /nologo /SUBSYSTEM:CONSOLE /OUT:living-world.exe ^
  ray_rcore.c.obj ray_rglfw.c.obj ray_raudio.c.obj ray_rmodels.c.obj ^
  ray_rshapes.c.obj ray_rtext.c.obj ray_rtextures.c.obj ray_utils.c.obj ^
  game_world.obj game_sim.obj game_main.obj ^
  user32.lib gdi32.lib winmm.lib shell32.lib opengl32.lib || goto :fail

echo [4/4] verification probe
REM The probe shares world.cpp and simulation.cpp with the game but opens no
REM raylib window, so it reports connectivity and resident movement headlessly.
cl /nologo /c /O2 /EHsc /std:c++17 /I"%INC%" /I"%ROOT%src" /Fo:probe_main.obj "%ROOT%tools\probe.cpp" || goto :fail
link /nologo /SUBSYSTEM:CONSOLE /OUT:probe.exe ^
  game_world.obj game_sim.obj probe_main.obj ^
  user32.lib gdi32.lib winmm.lib shell32.lib opengl32.lib || goto :fail

echo.
echo BUILD OK  -^>  build\living-world.exe
echo BUILD OK  -^>  build\probe.exe
echo.
echo Run build\probe.exe to verify world connectivity and resident movement.
popd
exit /b 0

:fail
echo.
echo BUILD FAILED
popd
exit /b 1