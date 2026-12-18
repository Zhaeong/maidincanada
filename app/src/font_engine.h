/* font_engine.h -- font parsing, strict C89.
 *
 * The header includes SDL itself (with the same per-build include
 * spelling main.c uses) so callers do not have to.
 */
#ifndef FONTENGINE_H
#define FONTENGINE_H

struct font_info{
    uint8_t font_stride_x;
    uint8_t font_stride_y;
};

struct font_info *load_font(SDL_Renderer *rend, const char *font_img_path);

#endif /* FONTENGINE_H */
