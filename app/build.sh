#!/usr/bin/env bash
# build.sh -- macOS counterpart to build.bat.
#
# Usage:
#   ./build.sh            full build (wasm + native)
#   ./build.sh -mac       skip WebAssembly, build only the native macOS app
#   ./build.sh native     legacy alias for -mac

set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"

# ---------------- 0. Source file discovery ----------------
# Every .c under src/ is a source. The list is collected once here and
# reused by all compiler invocations below (emcc, the clang C89
# conformance gate, clang), so adding a new .c to src/ needs no build.sh
# edit. The glob yields paths alphabetically; link order does not matter.
SRCS=()
shopt -s nullglob
for src in "$SCRIPT_DIR"/src/*.c; do
    SRCS+=("$src")
done
shopt -u nullglob

if [ "${#SRCS[@]}" -eq 0 ]; then
    echo "No .c sources found in src/."
    exit 1
fi

# "./build.sh -mac" (or the alias "native") skips the WebAssembly stage
# and builds only the native executable. No argument means the full build.
if [ "${1:-}" = "-mac" ] || [ "${1:-}" = "native" ]; then
    BUILD_WASM=0
else
    BUILD_WASM=1
fi

if [ "$BUILD_WASM" -eq 1 ]; then
    # ---------------- 1. WebAssembly build (emcc) ----------------
    # Locate emsdk: use an already-activated emcc on PATH if present,
    # otherwise source emsdk_env.sh from ../../emsdk (same relative
    # location as build.bat: maidincanada/../../emsdk), $EMSDK, or
    # ../emsdk next to this repo.
    EMSDK_DIR=""
    if ! command -v emcc >/dev/null 2>&1; then
        for candidate in \
            "${EMSDK:-}" \
            "$SCRIPT_DIR/../../emsdk" \
            "$SCRIPT_DIR/../emsdk"
        do
            if [ -n "$candidate" ] && [ -f "$candidate/emsdk_env.sh" ]; then
                EMSDK_DIR="$(cd "$candidate" && pwd)"
                # shellcheck disable=SC1091
                source "$EMSDK_DIR/emsdk_env.sh" >/dev/null 2>&1 || true
                if command -v emcc >/dev/null 2>&1; then
                    break
                fi
            fi
        done
    fi

    if ! command -v emcc >/dev/null 2>&1; then
        if [ -n "$EMSDK_DIR" ]; then
            EMSDK_HINT="$EMSDK_DIR"
        else
            EMSDK_HINT="$(cd "$SCRIPT_DIR/../.." && pwd)/emsdk"
        fi
        echo "emcc not found. Install and activate emsdk first:"
        echo "  cd \"$EMSDK_HINT\""
        echo "  ./emsdk install latest"
        echo "  ./emsdk activate latest"
        exit 1
    fi

    mkdir -p "$SCRIPT_DIR/out"

    # Strict C89 enforcement: the build hard-fails on anything that is not C89.
    #   -std=c89                            compile in ISO C89 (C90) mode
    #   -pedantic-errors                    any non-C89 construct (C99 syntax,
    #                                       GNU extensions, ...) is an error
    #   -Werror=declaration-after-statement mixed declarations/code are a
    #                                       warning even in C89 mode, so make
    #                                       that specific warning fatal too
    # --shell-file uses our own minimal page instead of the default shell.
    # --preload-file packs assets/ into out/index.data and mounts it at
    # /assets (the "@/assets" target) in the Emscripten virtual filesystem.
    # -g1 keeps whitespace in the generated JS and -sMINIFY_HTML=0 keeps the
    # HTML unminified, so out/index.js and out/index.html stay readable.
    if ! emcc "${SRCS[@]}" -O2 -o "$SCRIPT_DIR/out/index.html" \
        -sUSE_SDL=2 \
        --preload-file "$SCRIPT_DIR/assets@/assets" \
        --shell-file "$SCRIPT_DIR/shell.html" \
        -g1 -sMINIFY_HTML=0 \
        -std=c89 -pedantic-errors -Werror=declaration-after-statement; then
        echo "WASM build failed."
        exit 1
    fi

    echo "WASM build succeeded. Output in out/"

    # Also copy the four build outputs to the repository root.
    for artifact in index.html index.js index.wasm index.data; do
        if ! cp -f "$SCRIPT_DIR/out/$artifact" "$ROOT_DIR/"; then
            echo "Copy failed: $artifact"
            exit 1
        fi
    done

    echo "Copied index.html, index.js, index.wasm, index.data to $ROOT_DIR"
fi

# ---------------- 2. Native build (clang + SDL2.framework) ----------------
# Native output goes in out_mac/ (one level below app/, just like out_win/).
# The native code loads assets via SDL_GetBasePath() + "../assets/...",
# which therefore resolves to app/assets/ unchanged on macOS too.
SDL_DIR="$SCRIPT_DIR/third_party/SDL2-2.32.10"
SDL_FW="$SDL_DIR/SDL2.framework"
SDL_DMG="$SCRIPT_DIR/third_party/SDL2-2.32.10.dmg"
SDL_VERSION="2.32.10"
OUTMAC="$SCRIPT_DIR/out_mac"

# third_party ships the Windows VC package; fetch the matching macOS
# framework into SDL_DIR if it is not there yet (reusing the .dmg in
# third_party/ if it was already downloaded).
if [ ! -d "$SDL_FW" ]; then
    echo "SDL2.framework not found in $SDL_DIR; fetching SDL2 $SDL_VERSION for macOS..."
    if [ ! -f "$SDL_DMG" ]; then
        if ! curl -fL -o "$SDL_DMG" \
            "https://github.com/libsdl-org/SDL/releases/download/release-$SDL_VERSION/SDL2-$SDL_VERSION.dmg"; then
            echo "Failed to download SDL2-$SDL_VERSION.dmg"
            rm -f "$SDL_DMG"
            exit 1
        fi
    fi

    MNT="$(mktemp -d /tmp/sdl2_dmg.XXXXXX)"
    cleanup_dmg() {
        hdiutil detach "$MNT" -quiet >/dev/null 2>&1 || true
        rmdir "$MNT" >/dev/null 2>&1 || true
    }
    trap cleanup_dmg EXIT

    if ! hdiutil attach -nobrowse -readonly -mountpoint "$MNT" "$SDL_DMG" >/dev/null; then
        echo "Failed to mount $SDL_DMG"
        exit 1
    fi
    if [ ! -d "$MNT/SDL2.framework" ]; then
        echo "SDL2.framework not found inside $SDL_DMG"
        exit 1
    fi
    if ! cp -R "$MNT/SDL2.framework" "$SDL_DIR/"; then
        echo "Failed to copy SDL2.framework to $SDL_DIR"
        exit 1
    fi

    cleanup_dmg
    trap - EXIT
fi

# clang for the native C89 gate: use the system (Apple/Xcode CLT) clang,
# NOT emsdk's upstream clang -- emsdk's clang is a cross compiler with no
# default host target triple on macOS ('unknown target triple' error).
CLANG="$(command -v clang || echo /usr/bin/clang)"
CC="${CC:-$CLANG}"

mkdir -p "$OUTMAC"

# C89 hard-fail gate for the native code path (where __EMSCRIPTEN__ is
# not defined), with the same flags as the emcc stage above.
# Note on -F and -I: SDL2.framework's own headers include <SDL2/...>
# (resolved via -F"$SDL_DIR"), while our native sources include <SDL.h>
# directly (resolved via -I"$SDL_FW/Headers").
if ! "$CLANG" -std=c89 -pedantic-errors -Werror=declaration-after-statement \
    -fsyntax-only -F"$SDL_DIR" -I"$SDL_FW/Headers" "${SRCS[@]}"; then
    echo "C89 conformance check failed for the native branch."
    exit 1
fi

# Mirror build.bat's unoptimized debug build (/Za /W4 /Zi, no /O):
#   -g -O0                        debug info, unoptimized so stepping is accurate
#   -Wall -Wextra                 high warning level (like /W4)
# SDL2.framework is copied beside the binary (like SDL2.dll on Windows),
# and @executable_path is added to the rpath so it is found at runtime.
rm -rf "$OUTMAC/SDL2.framework"
if ! cp -R "$SDL_FW" "$OUTMAC/"; then
    echo "Copy failed: SDL2.framework"
    exit 1
fi

if ! "$CC" -std=c89 -pedantic-errors -Werror=declaration-after-statement \
    -Wall -Wextra -g -O0 \
    -F"$OUTMAC" -F"$SDL_DIR" -I"$SDL_FW/Headers" \
    "${SRCS[@]}" \
    -framework SDL2 -Wl,-rpath,@executable_path \
    -o "$OUTMAC/app"; then
    echo "Native build failed."
    exit 1
fi

echo "Native build succeeded: out_mac/app (uses out_mac/SDL2.framework)"
echo "Serve the web build with:  node serve.js"
# (Opening out/index.html directly with file:// will not work in most
# browsers because .wasm and index.data must be fetched over HTTP.)
