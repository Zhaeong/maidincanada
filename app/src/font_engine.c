#ifdef __EMSCRIPTEN__
#include <SDL2/SDL.h>
#else
#define SDL_MAIN_HANDLED   /* keep our own main(); no SDL2main glue needed */
#include <SDL.h>
#endif

#include "font_engine.h"


struct font_info *load_font(SDL_Renderer *rend, const char *font_img_path) {
    SDL_Surface *surface;
    SDL_Texture *tex;
    char path[384];

    struct font_info font = { 0, 0 };
    Uint32 *pixels;
    int pitch_px;
    Uint32 pixel;

    /* Nearest-neighbour sampling: this is pixel art, it must stay crisp
     * if it is ever scaled. SDL snapshots this hint when the texture is
     * created, so it has to be set before SDL_CreateTextureFromSurface. */
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");

#ifdef __EMSCRIPTEN__
    /* --preload-file mounts assets\ at /assets in the virtual FS and
     * the CWD there is /, so font_img_path is a plain MEMFS path. */
    SDL_snprintf(path, sizeof(path), "%s", font_img_path);
#else
    /* Resolve font_img_path against the executable's own directory, NOT the
     * process CWD, so the exe finds assets however it is started
     * (double-click, cmd from anywhere, a debugger, ...). SDL_GetBasePath
     * ends with a separator on Windows ("...\app\out_win\"). */
    {
        const char *base = SDL_GetBasePath();

        if (base == NULL) {
            base = "";   /* fall back to plain CWD-relative */
        }
        SDL_snprintf(path, sizeof(path), "%s%s", base, font_img_path);
    }
#endif

    surface = SDL_LoadBMP(path);
    if (surface == NULL) {
        SDL_Log("SDL_LoadBMP(\"%s\") failed: %s", font_img_path, SDL_GetError());
        return NULL;
    }

    /* BMPs can be 8-bit palettised or 24-bit; convert to a known layout first */
    surface = SDL_ConvertSurfaceFormat(surface, SDL_PIXELFORMAT_RGBA32, 0);

    pixels = (Uint32 *)surface->pixels;
    pitch_px   = surface->pitch / 4;          /* pixels per row, rows are padded */
    pixel   = pixels[0 * pitch_px + 0];    /* 0xRRGGBBAA */

    return &font;

}