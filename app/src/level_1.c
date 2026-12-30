
#include "level_1.h"
#include "font_engine.h"

/* Don't put in level_0_title.h since only .c needs it, the header should only declare what it's own declarations need*/
#include "game_globals.h"


static SDL_Rect start_button = {
    200,
    300,
    200,
    50
};

void level_1_init(SDL_Renderer *rend) {
    (void)rend;
    SDL_Log("Init level specific items");
}

void level_1_event(const SDL_Event *event) {
    if (event->type == SDL_MOUSEBUTTONDOWN &&
        event->button.button == SDL_BUTTON_LEFT) {
        SDL_Log("Title clicked at %d, %d", event->button.x, event->button.y);


        if (point_in_rect(event->button.x, event->button.y, start_button.x, start_button.y, start_button.w, start_button.h))
        {
            SDL_Log("Clicked Start");
            transition_level(GAME_LEVEL_TITLE);
        }
    }
}


void level_1_draw(SDL_Renderer *rend, int mouse_x, int mouse_y) {
    (void)mouse_x;
    (void)mouse_y;

    /* Level chooses its own background colour and draws its objects */
    SDL_SetRenderDrawColor(rend, 255, 165, 0, 255);
    SDL_RenderClear(rend);

    render_text(rend, 50, 50, "The quick brown fox juMps");
    render_text(rend, 50, 100, "over the Lazy Dog.");

    draw_square(rend, start_button.x, start_button.y, start_button.w, start_button.h, 255, 255, 0, 255);
    render_text(rend, 200, 300, "START");

    /* Cursor render last */
    render_image(rend, IMAGE_CURSOR, mouse_x, mouse_y);
}