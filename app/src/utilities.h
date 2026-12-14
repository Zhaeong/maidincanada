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

#endif /* UTILITIES_H */
