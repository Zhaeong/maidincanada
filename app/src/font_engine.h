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

struct font_info{
    uint8_t font_stride_x;
    uint8_t font_stride_y;
};

void load_font(SDL_Renderer *rend, struct font_info *font);

#endif /* FONTENGINE_H */
