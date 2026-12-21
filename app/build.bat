@echo off
setlocal enableextensions enabledelayedexpansion

:: ---------------- 0. Source file discovery ----------------
:: Every .c under src\ is a source. The list is collected once here and
:: reused by all three compiler invocations below (emcc, the clang C89
:: conformance gate, cl), so adding a new .c to src\ needs no build.bat
:: edit. The for-wildcard yields fully-qualified paths, alphabetically;
:: link order does not matter for these files. (Needs the
:: enabledelayedexpansion on setlocal above so the loop can append to
:: SRCS with !SRCS!.)
if not exist "%~dp0src\*.c" (
  echo No .c sources found in src\.
  exit /b 1
)

set "SRCS="
for %%I in ("%~dp0src\*.c") do set "SRCS=!SRCS! "%%~fI""

:: "build.bat -win" (or the legacy alias "build.bat native", which the
:: VS Code debug task uses so pressing F5 does not rebuild the wasm
:: package every time) skips the WebAssembly stage and builds only the
:: MSVC exe. No argument means the full build (wasm + native).
if /I "%~1"=="-win"   goto native
if /I "%~1"=="native" goto native

:: ---------------- 1. WebAssembly build (emcc) ----------------
call "%~dp0..\..\emsdk\emsdk_env.bat" >nul 2>&1

if not exist "%~dp0out" mkdir "%~dp0out"

:: Strict C89 enforcement: the build hard-fails on anything that is not C89.
::   -std=c89                            compile in ISO C89 (C90) mode
::   -pedantic-errors                    any non-C89 construct (C99 syntax,
::                                       GNU extensions, ...) is an error
::   -Werror=declaration-after-statement mixed declarations/code are a
::                                       warning even in C89 mode, so make
::                                       that specific warning fatal too
:: --shell-file uses our own minimal page (no Emscripten logo/controls,
:: just a thin border around the canvas) instead of the default shell.
:: --preload-file packs the assets\ tree into out\index.data (fetched over
:: HTTP alongside index.wasm). The "@/assets" target is essential: with no
:: explicit target the packager mounts an absolute source path at its
:: absolute location (/D:/Github/maidincanada/app/assets/...) in the
:: virtual filesystem, and SDL_LoadBMP("assets/img/...") then cannot find
:: the file. With the target the tree is mounted at /assets.
:: -g1 keeps whitespace in the generated JS and -sMINIFY_HTML=0 keeps the
:: HTML unminified, so out\index.js and out\index.html stay readable.
call emcc !SRCS! -O2 -o "%~dp0out\index.html" ^
    -sUSE_SDL=2 ^
    --preload-file "%~dp0assets@/assets" ^
    --shell-file "%~dp0shell.html" ^
    -g1 -sMINIFY_HTML=0 ^
    -std=c89 -pedantic-errors -Werror=declaration-after-statement

if ERRORLEVEL 1 (
  echo WASM build failed.
  exit /b 1
)

echo WASM build succeeded. Output in out\

:: Also copy the three build outputs to the repository root
:: (the parent directory of this script; %%~fI resolves it).
for %%I in ("%~dp0..") do set "ROOT=%%~fI"

copy /y "%~dp0out\index.html"  "%ROOT%\" >nul
if ERRORLEVEL 1 (echo Copy failed: index.html & exit /b 1)
copy /y "%~dp0out\index.js"    "%ROOT%\" >nul
if ERRORLEVEL 1 (echo Copy failed: index.js & exit /b 1)
copy /y "%~dp0out\index.wasm" "%ROOT%\" >nul
if ERRORLEVEL 1 (echo Copy failed: index.wasm & exit /b 1)
copy /y "%~dp0out\index.data" "%ROOT%\" >nul
if ERRORLEVEL 1 (echo Copy failed: index.data & exit /b 1)

echo Copied index.html, index.js, index.wasm, index.data to %ROOT%

:native
:: ---------------- 2. Native build (MSVC cl) ----------------
set "SDL2=%~dp0third_party\SDL2-2.32.10"
set "CLANG=%~dp0..\..\emsdk\upstream\bin\clang.exe"
set "OUTWIN=%~dp0out_win"

if not exist "%OUTWIN%" mkdir "%OUTWIN%"

:: C89 hard-fail gate for the native code path (where __EMSCRIPTEN__ is
:: not defined).  MSVC has no switch that rejects C99 mixed declarations
:: or // comments in C mode -- not even /Za -- so the native branch is
:: conformance-checked with clang first, using the same flags as the
:: emcc stage above.  The executable itself is still built by cl below.
"%CLANG%" -std=c89 -pedantic-errors -Werror=declaration-after-statement ^
    -fsyntax-only -I"%SDL2%\include" !SRCS!

if ERRORLEVEL 1 (
  echo C89 conformance check failed for the native branch.
  exit /b 1
)

call "E:\visualstudio2026\VC\Auxiliary\Build\vcvarsall.bat" x64

:: The cl build itself, mirroring the pixelizer project:
::   /Za  disables Microsoft language extensions (ANSI C89 mode)
::   /W4  high warning level
::   /Zi  emits debug info into the .objs, and /link /DEBUG:FULL merges
::       it into out_win\app.pdb. That .pdb is what lets VS Code bind
::       editor breakpoints to the running code. /DEBUG:FULL (not plain
::       /DEBUG, which since VS2017 means FASTLINK and would need the
::       .objs to stay on disk -- they are deleted below) and
::       /INCREMENTAL:NO (every build here is a full rebuild anyway).
::       No /O flag means cl stays unoptimized, so stepping is accurate.
:: /Fo names a DIRECTORY here (note the doubled backslash before the quote:
:: otherwise the trailing \" would be parsed as an escaped quote) because
:: every source in SRCS gets its own .obj.
cl /Za /W4 /Zi !SRCS! ^
    /I"%SDL2%\include" ^
    /Fe:"%OUTWIN%\app.exe" /Fo:"%OUTWIN%\\" ^
    /link /DEBUG:FULL /INCREMENTAL:NO /PDB:"%OUTWIN%\app.pdb" ^
    /LIBPATH:"%SDL2%\lib\x64" SDL2.lib

if ERRORLEVEL 1 (
  echo Native build failed.
  exit /b 1
)

:: One .obj per source in SRCS; clean them all (this also drops stale
:: .obj files from sources that no longer exist).
del "%OUTWIN%\*.obj" >nul 2>&1

:: app.exe needs SDL2.dll beside it to run.
copy /y "%SDL2%\lib\x64\SDL2.dll" "%OUTWIN%\" >nul
if ERRORLEVEL 1 (echo Copy failed: SDL2.dll & exit /b 1)

echo Native build succeeded: out_win\app.exe (needs out_win\SDL2.dll)
echo Serve the web build with:  node serve.js
:: (Opening out\index.html directly with file:// will not work in most
:: browsers because .wasm and .index.data must be fetched over HTTP.)
