/* font_engine.h -- font parsing, strict C89.
 *
 * The header includes SDL itself (with the same per-build include
 * spelling main.c uses) so callers do not have to.
 */
#ifndef FONTENGINE_H
#define FONTENGINE_H

#ifdef __EMSCRIPTEN__

#define IMAGE_PATH_FONT "assets/img/font.bmp"
#else
#define IMAGE_PATH_FONT "../assets/img/font.bmp"
#endif

#define BORDER_R 192
#define BORDER_G 192
#define BORDER_B 192
#define BORDER_A 255

#define FONT_STRIDE 24
#define NUM_CHARS 26

struct font_info{
    char    supported_chars[NUM_CHARS];
    uint8_t font_start_x[NUM_CHARS];
    uint8_t font_end_x[NUM_CHARS];
    uint8_t font_start_y[NUM_CHARS];    
    uint8_t font_end_y[NUM_CHARS];
};

void load_font(SDL_Renderer *rend);

#endif /* FONTENGINE_H */
