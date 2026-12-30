#ifdef __EMSCRIPTEN__
#include <SDL2/SDL.h>
#else
#define SDL_MAIN_HANDLED   /* keep our own main(); no SDL2main glue needed */
#include <SDL.h>
#endif

#include "font_engine.h"

struct font_info my_font = {
    /* supported_chars */
    { 'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z', ' ', 'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i', 'j', 'k', 'l', 'm', 'n', 'o', 'p', 'q', 'r', 's', 't', 'u', 'v', 'w', 'x', 'y', 'z', '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', '.', ',' },
    {  8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8 },
    { 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16 }
};

SDL_Surface *surface;
SDL_Texture *font_texture;

void load_font(SDL_Renderer *rend) {
    SDL_Surface *converted;
    char path[384];

    Uint32 *pixels;
    int pitch_px;

    int i, j;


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
    converted = SDL_ConvertSurfaceFormat(surface, SDL_PIXELFORMAT_RGBA32, 0);
    SDL_FreeSurface(surface);
    surface = converted;


    if (SDL_MUSTLOCK(surface)) {
        SDL_LockSurface(surface);
    }

    pixels = (Uint32 *)surface->pixels;
    pitch_px   = surface->pitch / 4;          /* pixels per row, rows are padded */


    for( i = 0; i < NUM_CHARS; i++) {
        Uint8 r = 0, g = 0, b = 0, a = 0;
        Uint32 pixel;
        int char_x = i * FONT_STRIDE;
        int char_y = 0;

        int mid_x = char_x + FONT_STRIDE/2;
        int mid_y = char_y + surface->h/2;

        int left_pad = 0;
        int top_pad = 0;

        /* left pad */
        pixel = pixels[mid_y * pitch_px + char_x]; 
        SDL_GetRGBA(pixel, surface->format, &r, &g, &b, &a);  
        while (! (r == 255 && g == 255 && b == 255 && a == 255 )) { 
            char_x += 1;   
            left_pad += 1;
            /* y * pitch + x */
            pixel = pixels[mid_y * pitch_px + char_x]; 
            SDL_GetRGBA(pixel, surface->format, &r, &g, &b, &a);             
        }

        /* top pad */
        pixel = pixels[char_y * pitch_px + mid_x]; 
        SDL_GetRGBA(pixel, surface->format, &r, &g, &b, &a);  
        while (! (r == 255 && g == 255 && b == 255 && a == 255 )) { 
            char_y += 1;   
            top_pad += 1;
            /* y * pitch + x */
            pixel = pixels[char_y * pitch_px + mid_x]; 
            SDL_GetRGBA(pixel, surface->format, &r, &g, &b, &a);             
        }

        my_font.char_x[i] = (uint16_t) ((i * FONT_STRIDE) + left_pad);
        my_font.char_w[i] = (uint16_t) (FONT_STRIDE - (left_pad * 2));
        my_font.char_y[i] = (uint16_t) top_pad;
        my_font.char_h[i] = (uint16_t) (surface->h - (top_pad * 2));

        SDL_Log("char %d ('%c'): left_pad = %u, top_pad = %u, w = %u", i, my_font.supported_chars[i], (unsigned) left_pad, (unsigned) top_pad, (unsigned) my_font.char_w[i]);
    }


    /* Iterate row by row using pitch to avoid memory alignment issues */
    /* Can also use SDL_SetColorKey to remove the pixels by color, ah well*/
    for (i = 0; i < surface->h; i++) {
        /* Pitch is in bytes, so advance a Uint8 pointer by y * pitch, then cast to Uint32* */
        Uint32 *row = (Uint32 *)((Uint8 *)surface->pixels + i * surface->pitch);
        
        for (j = 0; j < surface->w; j++) {
            Uint8 r, g, b, a;
            SDL_GetRGBA(row[j], surface->format, &r, &g, &b, &a);
            
            /* if white, kill the alpha*/
            if (r == 255 && g == 255 && b == 255) {
                row[j] = SDL_MapRGBA(surface->format, r, g, b, 0);
            }
        }
    }
    if (SDL_MUSTLOCK(surface)) {
        SDL_UnlockSurface(surface);
    }

    /* SDL_ConvertSurfaceFormat from the palettised BMP (no alpha mask) leaves
     * surface->blendMode as SDL_BLENDMODE_NONE, and SDL_CreateTextureFromSurface
     * copies that onto the texture -- ignoring our alpha=0 pixels. Enable alpha
     * blending explicitly so the transparent background is not drawn opaque. */
    SDL_SetSurfaceBlendMode(surface, SDL_BLENDMODE_BLEND);

    font_texture = SDL_CreateTextureFromSurface(rend, surface);
    if (font_texture != NULL) {
        SDL_SetTextureBlendMode(font_texture, SDL_BLENDMODE_BLEND);
    }

}


void render_text(SDL_Renderer *rend, Uint32 x, Uint32 y, const char *text) {
    size_t string_idx;
    size_t font_idx;

    if (!text) return;

    for (string_idx = 0; text[string_idx] != '\0'; string_idx++) {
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
        char current = text[string_idx];

        for (font_idx = 0; my_font.supported_chars[font_idx] != current; font_idx++);

        /*SDL_Log("char: %c, idx: %lu, w = %u, x = %u ",  current, font_idx, my_font.char_w[font_idx], x);*/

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


