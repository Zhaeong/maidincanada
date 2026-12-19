#ifdef __EMSCRIPTEN__
#include <SDL2/SDL.h>
#else
#define SDL_MAIN_HANDLED   /* keep our own main(); no SDL2main glue needed */
#include <SDL.h>
#endif

#include "font_engine.h"

struct font_info my_font = {
    /* supported_chars */
    { 'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z' },
    /* font_stride_x (example 8px width for all 26) */
    {  8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8 },
    /* font_stride_y (example 16px height for all 26) */
    { 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16 }
};

SDL_Surface *surface;
SDL_Texture *tex;

void load_font(SDL_Renderer *rend) {

    char path[384];

    Uint32 *pixels;
    int pitch_px;
    Uint32 pixel;

    Uint8 r = 0, g = 0, b = 0, a = 0;

    Uint8 num_pad = 0;

    /* Nearest-neighbour sampling: this is pixel art, it must stay crisp
     * if it is ever scaled. SDL snapshots this hint when the texture is
     * created, so it has to be set before SDL_CreateTextureFromSurface. */
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");

#ifdef __EMSCRIPTEN__
    /* --preload-file mounts assets\ at /assets in the virtual FS and
     * the CWD there is /, so IMAGE_PATH_FONT is a plain MEMFS path. */
    SDL_snprintf(path, sizeof(path), "%s", IMAGE_PATH_FONT);
#else
    /* Resolve IMAGE_PATH_FONT against the executable's own directory, NOT the
     * process CWD, so the exe finds assets however it is started
     * (double-click, cmd from anywhere, a debugger, ...). SDL_GetBasePath
     * ends with a separator on Windows ("...\app\out_win\"). */
    {
        const char *base = SDL_GetBasePath();

        if (base == NULL) {
            base = "";   /* fall back to plain CWD-relative */
        }
        SDL_snprintf(path, sizeof(path), "%s%s", base, IMAGE_PATH_FONT);
    }
#endif

    surface = SDL_LoadBMP(path);
    if (surface == NULL) {
        SDL_Log("SDL_LoadBMP(\"%s\") failed: %s", IMAGE_PATH_FONT, SDL_GetError());
    }

    /* BMPs can be 8-bit palettised or 24-bit; convert to a known layout first */
    surface = SDL_ConvertSurfaceFormat(surface, SDL_PIXELFORMAT_RGBA32, 0);

    pixels = (Uint32 *)surface->pixels;
    pitch_px   = surface->pitch / 4;          /* pixels per row, rows are padded */

    while (! (r == 255 && g == 255 && b == 255 && a == 255 ))
    {    
        /* y * pitch + x*/
        pixel   = pixels[num_pad * pitch_px + num_pad];    /* 0xRRGGBBAA */
        
        SDL_GetRGBA(pixel, surface->format, &r, &g, &b, &a);

        if (r == BORDER_R && g == BORDER_G && b == BORDER_B && a == BORDER_A ) {
            SDL_Log("pixel: %u", pixel);
        }

        num_pad += 1;
        
    }

    SDL_Log("pixel: %u", num_pad);


}