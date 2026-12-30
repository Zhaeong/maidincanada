/* utilities.c -- implementation of utilities.h, strict C89. */

#ifdef __EMSCRIPTEN__
#include <SDL2/SDL.h>
#else
#define SDL_MAIN_HANDLED   /* keep our own main(); no SDL2main glue needed */
#include <SDL.h>
#endif

#include "utilities.h"
#include "game_globals.h"



void remove_pixel_by_color(SDL_Surface *surface, Uint8 in_r, Uint8 in_g, Uint8 in_b) {
    SDL_SetColorKey(surface, SDL_TRUE, SDL_MapRGB(surface->format, in_r, in_g, in_b));
    SDL_SetSurfaceBlendMode(surface, SDL_BLENDMODE_BLEND);
}

struct image_info images;

SDL_Texture *load_image(SDL_Renderer *rend, const char *img_path, const SDL_Color *color_key) {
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
        SDL_Log("SDL_LoadBMP(\"%s\") failed: %s", path, SDL_GetError());
        return NULL;
    }

    if (color_key != NULL) {
        remove_pixel_by_color(surface, color_key->r, color_key->g, color_key->b);
    }

    tex = SDL_CreateTextureFromSurface(rend, surface);
    SDL_FreeSurface(surface);
    if (tex == NULL) {
        SDL_Log("SDL_CreateTextureFromSurface failed: %s", SDL_GetError());
        return NULL;
    }

    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);

    return tex;
}


/* Load the app's bitmap as a texture (utilities.c does the actual file
 * loading) and center it at its natural size. Must run after the
 * renderer exists (textures belong to a renderer). On any failure
 * image stays NULL and draw() keeps drawing the square.
 */
void setup_images(SDL_Renderer *rend) {
    
    const char *image_str_list[] = IMAGE_LIST;
    const SDL_Color cursor_bg = { 192, 192, 192, 255 };
    size_t i;

    for (i = 0; image_str_list[i] != NULL; i++) {

        SDL_Texture *tex;
        int w, h;

        tex = load_image(rend, image_str_list[i],
                         (i == IMAGE_CURSOR) ? &cursor_bg : NULL);
        if (tex == NULL) {
            SDL_Log("Failed to load image: %d", (int)i);
            return;
        }

        if (SDL_QueryTexture(tex, NULL, NULL, &w, &h) != 0) {
            SDL_Log("SDL_QueryTexture failed: %s", SDL_GetError());
            SDL_DestroyTexture(tex);
            return;
        }

        images.image_texture[i] = tex;
        images.image_rect[i].w = w;
        images.image_rect[i].h = h;
        images.image_rect[i].x = 0;
        images.image_rect[i].y = 0;
    }

}


void render_image(SDL_Renderer *rend, uint16_t image_idx, int x, int y) {

    SDL_Rect dst_rect;
    dst_rect.x = x;
    dst_rect.y = y;
    dst_rect.w = images.image_rect[image_idx].w;
    dst_rect.h = images.image_rect[image_idx].h;
    
    if (images.image_texture[image_idx] != NULL) {
        SDL_RenderCopy(rend, images.image_texture[image_idx], &images.image_rect[image_idx], &dst_rect);
    } else {
        SDL_SetRenderDrawColor(rend, 0, 0, 255, 255);
        SDL_RenderFillRect(rend, &dst_rect);
        SDL_Log("Failed to render image: %d", image_idx);
    } 

}


/* Parameter is deliberately not called 'renderer': that would hide the
 * file-scope renderer and trip /W4's C4459. */
void fade_screen(SDL_Renderer *rend, Uint8 is_fade_in) {

    SDL_Rect canvas_full = {
        0,
        0,
        CANVAS_SIZE_X,
        CANVAS_SIZE_Y
    };

    SDL_SetRenderDrawBlendMode(rend, SDL_BLENDMODE_BLEND);

    SDL_SetRenderDrawColor(rend, 0, 0, 0, g_fade_alpha);

    
    SDL_RenderFillRect(rend, &canvas_full);

    if ( is_fade_in == 1 ) {
        if ( g_fade_alpha > 0) {
            g_fade_alpha -= 5;
        } else {
            g_fade_alpha = 0;
        }
    } else {
        if ( g_fade_alpha < 255) {
            g_fade_alpha += 5;
        } else {
            g_fade_alpha = 255;
        }
    }
    
}

void draw_square(SDL_Renderer *rend, int x, int y, int w, int h, Uint8 r, Uint8 g, Uint8 b, Uint8 a) {
    SDL_Rect square;

    square.x = x;
    square.y = y;
    square.w = w;
    square.h = h;

    SDL_SetRenderDrawColor(rend, r, g, b, a);

    SDL_RenderFillRect(rend, &square);

}

int point_in_rect(int px, int py, int rx, int ry, int rw, int rh) {
    return px >= rx && px <= rx + rw &&
           py >= ry && py <= ry + rh;
}

void transition_level(int level_index) {
    g_is_fade_in = 0;
    g_next_level = level_index;
}