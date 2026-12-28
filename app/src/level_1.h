#ifndef LEVEL1TITLE_H
#define LEVEL1TITLE_H

#include "utilities.h"


void level_1_init(SDL_Renderer *rend);
void level_1_event(const SDL_Event *event);
void level_1_draw(SDL_Renderer *rend, int mouse_x, int mouse_y);

#endif /* LEVEL1TITLE_H */

