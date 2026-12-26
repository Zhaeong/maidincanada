#ifndef LEVEL0TITLE_H
#define LEVEL0TITLE_H

#include "utilities.h"


void level_0_init(SDL_Renderer *rend);
void level_0_event(const SDL_Event *event);
void level_0_update(int mouse_x, int mouse_y);
void level_0_draw(SDL_Renderer *rend, int mouse_x, int mouse_y);

#endif /* LEVEL0TITLE_H */

