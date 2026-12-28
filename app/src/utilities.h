/* utilities.h -- small reusable helpers, strict C89.
 *
 * The header includes SDL itself (with the same per-build include
 * spelling main.c uses) so callers do not have to.
 */
#ifndef UTILITIES_H
#define UTILITIES_H

#ifdef __EMSCRIPTEN__
#include <SDL2/SDL.h>
#else
#include <SDL.h>
#endif

/* Texture loading logic, make sure num texture matches the image list */

#define NUM_TEXTURES 2
#define IMAGE_CURSOR  0
#define IMAGE_TRUDEAU 1

#ifdef __EMSCRIPTEN__
#define IMAGE_LIST {                           \
    "assets/img/cursor.bmp",                   \
    "assets/img/trudeau_9x16_p04.bmp",         \
    NULL                                       \
}
#else
#define IMAGE_LIST {                           \
    "../assets/img/cursor.bmp",                \
    "../assets/img/trudeau_9x16_p04.bmp",      \
    NULL                                       \
}
#endif


struct image_info{
    uint16_t image_idx[NUM_TEXTURES];
    SDL_Texture *image_texture[NUM_TEXTURES];    
    SDL_Rect image_rect[NUM_TEXTURES];   
};

/* Load a BMP from img_path as a texture for the given renderer.
 *
 * img_path is interpreted per build:
 *   - Emscripten: a path in the virtual filesystem (build.bat's
 *     --preload-file mounts the assets\ tree at /assets).
 *   - Native: resolved against the executable's own directory
 *     (SDL_GetBasePath), so it is relative to out_win\ and works however
 *     the exe is launched.
 *
 * The texture is created with nearest-neighbour sampling (pixel art must
 * stay crisp if it is ever scaled).
 *
 * Returns the texture, or NULL on failure after logging the SDL error
 * via SDL_Log (visible in the browser console / program stderr).
 */
SDL_Texture *load_image(SDL_Renderer *rend, const char *img_path);

void setup_images(SDL_Renderer *rend);

void render_image(SDL_Renderer *rend, uint16_t image_idx, int x, int y);

void fade_screen(SDL_Renderer *rend, Uint8 is_fade_in);

void draw_square(SDL_Renderer *rend, int x, int y, int w, int h, Uint8 r, Uint8 g, Uint8 b, Uint8 a);

int point_in_rect(int px, int py, int rx, int ry, int rw, int rh);

void transition_level(int level_index);

#endif /* UTILITIES_H */
