/* bitmap display -- SDL2, strict C89.
 *
 * Two builds, one source:
 *   - WebAssembly (emcc): uses <SDL2/SDL.h> and the browser animation loop
 *   - Native (MSVC cl):   uses the flat <SDL.h> from the SDL2 VC package
 *     (app\third_party\SDL2-2.32.10) and a classic polling event loop
 */

#ifdef __EMSCRIPTEN__
#include <SDL2/SDL.h>
#include <emscripten.h>
#else
#define SDL_MAIN_HANDLED   /* keep our own main(); no SDL2main glue needed */
#include <SDL.h>
#endif

#include "utilities.h"
#include "font_engine.h"

#define CANVAS_SIZE_X 640
#define CANVAS_SIZE_Y 480
#define SQUARE_SIZE 128

/* frametime, 60FPS ~= 16ms per frame*/
#define FRAME_TIME 16

/* Where the bitmap comes from in each build.
 *   Emscripten: build.bat's --preload-file packs assets\ into the
 *     .data package, mounted at /assets in the virtual filesystem.
 *   Native: resolved against out_win\ (the exe's own directory, via
 *     SDL_GetBasePath), so assets\ sits one directory up from the exe.
 */


static SDL_Renderer *renderer;

/* Cleared by run_game() on SDL_QUIT so main()'s native loop can exit;
 * run_game must stay void(void) for emscripten_set_main_loop. */
static int app_running = 1;



Uint8 fade_alpha = 255;


Uint64 frame_start = 0;
Uint64 last_frame_start = 0;   /* start time of the previous run_game() call */
Uint64 time_since_draw = 0;

SDL_Rect canvas_full = {
        0,
        0,
        CANVAS_SIZE_X,
        CANVAS_SIZE_Y
    };

SDL_Rect square = {
        (CANVAS_SIZE_X - SQUARE_SIZE) / 2,
        (CANVAS_SIZE_Y - SQUARE_SIZE) / 2,
        SQUARE_SIZE,
        SQUARE_SIZE
    };


/* Parameter is deliberately not called 'renderer': that would hide the
 * file-scope renderer and trip /W4's C4459. */
void fade_in(SDL_Renderer *rend) {

    SDL_SetRenderDrawBlendMode(rend, SDL_BLENDMODE_BLEND);

    SDL_SetRenderDrawColor(rend, 0, 0, 0, fade_alpha);
    SDL_RenderFillRect(rend, &canvas_full);

    if ( fade_alpha > 0) {
        fade_alpha -= 5;
    } else {
        fade_alpha = 0;
    }
}

static Uint64 draw(int mouse_x, int mouse_y) {
    /* returns elapsed time it took to draw frame*/
    Uint64 draw_start = SDL_GetTicks64();
    Uint64 draw_end;

    SDL_SetRenderDrawColor(renderer, 255, 165, 0, 255);
    SDL_RenderClear(renderer);

    render_image(renderer, IMAGE_TRUDEAU, 100, 100);

    render_text(renderer, 50, 50, "MaID IN CANADA");

    /* Cursor render last */
    render_image(renderer, IMAGE_CURSOR, mouse_x, mouse_y);

    /* fade_in before render so all textures fade in*/
    fade_in(renderer);
    SDL_RenderPresent(renderer);

    draw_end = SDL_GetTicks64();
    return draw_end - draw_start;
}

static void run_game(void) {
    int mouse_x, mouse_y;
    SDL_Event event;

    frame_start = SDL_GetTicks64();

    /* Need to use time since last draw since the browser calls run_game() once per requestAnimationFrame, ~16.67ms apart */
    time_since_draw += frame_start - last_frame_start;
    last_frame_start = frame_start;

    SDL_GetMouseState(&mouse_x, &mouse_y);
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            SDL_Log("quit");
            app_running = 0;
#ifdef __EMSCRIPTEN__
            /* Web: stop the browser main loop; main() never resumes
             * past emscripten_set_main_loop(..., simulate=1). */
            emscripten_cancel_main_loop();
#endif
            SDL_Quit();
            return;
        } 
        if (event.type == SDL_MOUSEBUTTONDOWN) {
            if (event.button.button == SDL_BUTTON_LEFT) {
                int x = event.button.x;
                int y = event.button.y;
                SDL_Log("clicked: %d, %d", x, y);
            }
        }
    }

    /*
        Note: 1000 / frametime == FPS
        SDL_Log("elapsed: %llu)", 1000/(FRAME_TIME - elapsed));
    */
    if (time_since_draw > FRAME_TIME) {
        draw(mouse_x, mouse_y);
        time_since_draw = 0;
    }
}



int main(void) {
    SDL_Window *window;

    SDL_Init(SDL_INIT_VIDEO);

    SDL_CreateWindowAndRenderer(CANVAS_SIZE_X, CANVAS_SIZE_Y, 0, &window, &renderer);

    SDL_ShowCursor(SDL_DISABLE);

    setup_images(renderer);

    load_font(renderer);
    

#ifdef __EMSCRIPTEN__
    /* Render via the browser's animation loop. Drawing only once in main()
     * leaves the canvas blank: without a main loop the WebGL drawing buffer
     * is cleared when the frame is composited.
     * 0 == use the browser's requestAnimationFrame
     * 1 == simulate an infinite loop so local stack variables aren't torn down prematurely
     */
    emscripten_set_main_loop(run_game, 0, 1);
#else
    /* Native: keep drawing until the window is closed. */
    {
        while (app_running) {
            run_game();
            /* SDL_Delay(16); */
        }
    }
#endif

/*     if (image != NULL) {
        SDL_DestroyTexture(image);
    } */
    SDL_Quit();
    return 0;
}
