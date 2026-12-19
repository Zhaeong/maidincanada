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
SDL_Texture *font_texture;

void load_font(SDL_Renderer *rend) {

    char path[384];

    Uint32 *pixels;
    int pitch_px;
    Uint32 pixel;

    Uint8 r = 0, g = 0, b = 0, a = 0;

    int num_chars = 0;
    int char_x = 0, char_y = 0;
    int i;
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

    num_chars = surface->w / FONT_STRIDE;

    /* BMPs can be 8-bit palettised or 24-bit; convert to a known layout first */
    surface = SDL_ConvertSurfaceFormat(surface, SDL_PIXELFORMAT_RGBA32, 0);

    pixels = (Uint32 *)surface->pixels;
    pitch_px   = surface->pitch / 4;          /* pixels per row, rows are padded */

    num_chars = surface->w / FONT_STRIDE;
    for( i = 0; i < num_chars; i++) {

        char_x = i * FONT_STRIDE;
        char_y = 0;
        /* Find the char's padding */
        pixel = pixels[char_y * pitch_px + char_x]; 
        SDL_GetRGBA(pixel, surface->format, &r, &g, &b, &a);  
        while (! (r == 255 && g == 255 && b == 255 && a == 255 )) { 
            char_x += 1;   
            char_y += 1;   
            /* y * pitch + x */
            pixel = pixels[char_y * pitch_px + char_x]; 
            SDL_GetRGBA(pixel, surface->format, &r, &g, &b, &a);  
           
        }

        num_pad = (Uint8) char_y; /* steps taken == border thickness */

        SDL_Log("char %d ('%c'): num_pad = %u", i, my_font.supported_chars[i], (unsigned) num_pad);

        my_font.char_x[i] = (uint8_t) ((i * FONT_STRIDE) + num_pad);
        my_font.char_w[i]   =  (uint8_t) (FONT_STRIDE - (num_pad * 2));
        my_font.char_y[i] = num_pad;
        my_font.char_h[i]   = (uint8_t) (surface->h - (num_pad * 2));
    }

    font_texture = SDL_CreateTextureFromSurface(rend, surface);

    SDL_Log("pixel: %u", char_y);


}


void render_text(SDL_Renderer *rend, Uint32 x, Uint32 y, const char *text) {
    size_t string_idx;
    size_t font_idx;

    SDL_Rect rect_src = {
        0,
        0,
        0,
        0
    };

    SDL_Rect rect_dst = {
        0,
        0,
        0,
        0
    };

    if (!text) return;

    for (string_idx = 0; text[string_idx] != '\0'; string_idx++) {
        char current = text[string_idx];

        for (font_idx = 0; my_font.supported_chars[font_idx] != current; font_idx++);

        /*SDL_Log("char: %c, idx: %lu", current, font_idx);*/

        rect_src.x = my_font.char_x[font_idx];
        rect_src.y = my_font.char_y[font_idx];
        rect_src.w = my_font.char_w[font_idx];
        rect_src.h = my_font.char_h[font_idx];

        rect_dst.x = x;
        /* The padding * 2 is to bottom align all the characters*/
        rect_dst.y = y + (my_font.char_y[font_idx] * 2);
        rect_dst.w = my_font.char_w[font_idx];
        rect_dst.h = my_font.char_h[font_idx];

        SDL_RenderCopy(rend, font_texture, &rect_src, &rect_dst);

        x += my_font.char_w[font_idx];

    }

}


