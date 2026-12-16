/* utilities.c -- implementation of utilities.h, strict C89. */

#ifdef __EMSCRIPTEN__
#include <SDL2/SDL.h>
#else
#define SDL_MAIN_HANDLED   /* keep our own main(); no SDL2main glue needed */
#include <SDL.h>
#endif

#include "utilities.h"


SDL_Texture *load_image(SDL_Renderer *rend, const char *img_path) {
    SDL_Surface *surface;
    SDL_Texture *tex;
    char path[384];

    /* Nearest-neighbour sampling: this is pixel art, it must stay crisp
     * if it is ever scaled. SDL snapshots this hint when the texture is
     * created, so it has to be set before SDL_CreateTextureFromSurface. */
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");

#ifdef __EMSCRIPTEN__
    /* --preload-file mounts assets\ at /assets in the virtual FS and
     * the CWD there is /, so img_path is a plain MEMFS path. */
    SDL_snprintf(path, sizeof(path), "%s", img_path);
#else
    /* Resolve img_path against the executable's own directory, NOT the
     * process CWD, so the exe finds assets however it is started
     * (double-click, cmd from anywhere, a debugger, ...). SDL_GetBasePath
     * ends with a separator on Windows ("...\app\out_win\"). */
    {
        const char *base = SDL_GetBasePath();

        if (base == NULL) {
            base = "";   /* fall back to plain CWD-relative */
        }
        SDL_snprintf(path, sizeof(path), "%s%s", base, img_path);
    }
#endif

    surface = SDL_LoadBMP(path);
    if (surface == NULL) {
        SDL_Log("SDL_LoadBMP(\"%s\") failed: %s", img_path, SDL_GetError());
        return NULL;
    }

    tex = SDL_CreateTextureFromSurface(rend, surface);
    SDL_FreeSurface(surface);
    if (tex == NULL) {
        SDL_Log("SDL_CreateTextureFromSurface failed: %s", SDL_GetError());
        return NULL;
    }

    return tex;
}
