# Basic Emscripten App

A minimal C program compiled to WebAssembly with Emscripten. It uses SDL2
(bundled with Emscripten via `-sUSE_SDL=2`) to draw
`assets/img/trudeau_9x16_p04.bmp` centered on a 512×512 canvas, fading in
from black.

See live at: https://zhaeong.github.io/maidincanada/

## Layout

- `src/main.c` — the C source. Loads `assets/img/trudeau_9x16_p04.bmp`,
  centers it (272×480) on a 512×512 SDL window (mapped to the page's
  `<canvas>`), fading in from black. Falls back to a blue square if the
  bitmap is missing.
- `src/utilities.[ch]` — reusable helpers. `load_image(renderer, path, color_key)`
  loads a BMP as a texture (keying `color_key` to transparent when non-NULL),
  handling per-build path resolution (MEMFS paths on Emscripten, exe-relative
  `SDL_GetBasePath` natively) and nearest-neighbour sampling.
- `assets/img/` — bitmaps drawn by the app. Packed into the build via
  `--preload-file assets` and mounted at `/assets` in the Emscripten
  virtual filesystem; loaded natively relative to `out_win\app.exe`.
- `build.bat` — sets up the emsdk environment (from `../emsdk`) and compiles
  to `out/index.html` + `.js` + `.wasm` + `.data`.

## Build

First need to install emsdk:

```
python first needs to be installed (e.g. use miniforge)
git clone https://github.com/emscripten-core/emsdk.git
cd emsdk
.\emsdk install latest
.\emsdk activate latest
The can activate for later use:
emsdk_env.bat
```
Afterwards the build.bat script should handle all that:
```
build.bat

Which does:
emcc src\main.c -O2 -o out\index.html -sUSE_SDL=2 --preload-file assets --shell-file shell.html -g1 -sMINIFY_HTML=0
```

(`--shell-file` uses the minimal page in `shell.html` instead of the default
Emscripten-branded one; `-g1` and `-sMINIFY_HTML=0` keep the generated
JS/HTML readable rather than minified.)

On macOS, use `build.sh` instead (activate emsdk first with
`source ../../emsdk/emsdk_env.sh` once installed, or let the script find
`../../emsdk/emsdk_env.sh`):

```
./build.sh          # wasm + native (outputs out_mac/app)
./build.sh -mac     # native only, skips wasm
```

If `SDL2.framework` is missing from `third_party/SDL2-2.32.10/`, `build.sh`
automatically downloads SDL2 2.32.10 for macOS into `third_party/`.



## Run

The generated `.wasm` must be served over HTTP (not opened via `file://`):

```
node serve.js
```

Or

```
python3.12 -m http.server 8000 --directory out
```

(or `python -m http.server --directory out`, if a real Python is on PATH —
on this machine the `python` alias is the Microsoft Store stub, so use
`D:\miniconda\python.exe` explicitly).

Then open http://localhost:8000 — the canvas on the shell page shows the
bitmap fading in. (Rendering needs a browser, so `node out/index.js` is not
applicable for this version.)
