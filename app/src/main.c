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
#ifdef __EMSCRIPTEN__
#define IMAGE_PATH_TRUDEAU "assets/img/trudeau_9x16_p04.bmp"
#define IMAGE_PATH_FONT "assets/img/font.bmp"
#else
#define IMAGE_PATH_TRUDEAU "../assets/img/trudeau_9x16_p04.bmp"
#define IMAGE_PATH_FONT "../assets/img/font.bmp"
#endif

static SDL_Renderer *renderer;

/* Font*/
static SDL_Texture *font_image;   
static SDL_Rect font_rect; 

/* Trudeau*/
static SDL_Texture *image;    
static SDL_Rect image_rect;   

Uint8 fade_alpha = 255;


Uint64 frame_start = 0;
Uint64 frame_end = 0;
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
/* Load the app's bitmap as a texture (utilities.c does the actual file
 * loading) and center it at its natural size. Must run after the
 * renderer exists (textures belong to a renderer). On any failure
 * image stays NULL and draw() keeps drawing the square.
 */
static void setup_images(void) {
    
    SDL_Texture *tex;
    int w, h;

    tex = load_image(renderer, IMAGE_PATH_TRUDEAU);
    if (tex == NULL) {
        return;
    }

    if (SDL_QueryTexture(tex, NULL, NULL, &w, &h) != 0) {
        SDL_Log("SDL_QueryTexture failed: %s", SDL_GetError());
        SDL_DestroyTexture(tex);
        return;
    }

    image = tex;
    image_rect.w = w;
    image_rect.h = h;
    image_rect.x = (CANVAS_SIZE_X - w) / 2;
    image_rect.y = (CANVAS_SIZE_Y - h) / 2;

    tex = load_image(renderer, IMAGE_PATH_FONT);
    if (tex == NULL) {
        return;
    }

        if (SDL_QueryTexture(tex, NULL, NULL, &w, &h) != 0) {
        SDL_Log("SDL_QueryTexture failed: %s", SDL_GetError());
        SDL_DestroyTexture(tex);
        return;
    }

    font_image = tex;
    font_rect.w = 23;
    font_rect.h = 28;
    font_rect.x = 20;
    font_rect.y = 20;

}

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

    if (image != NULL) {
        /* NULL source rect: draw the whole bitmap into image_rect. */
        SDL_RenderCopy(renderer, image, NULL, &image_rect);
    } else {
        /* Fallback while the bitmap is unavailable: the blue square. */
        SDL_SetRenderDrawColor(renderer, 0, 0, 255, 255);
        SDL_RenderFillRect(renderer, &square);
    }

    render_text(renderer, 50, 50, "MaID IN CANADA");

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

    SDL_GetMouseState(&mouse_x, &mouse_y);
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            SDL_Log("quit");
            SDL_Quit();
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

    frame_end = SDL_GetTicks64();
    time_since_draw += frame_end - frame_start;

}



int main(void) {
    SDL_Window *window;

    SDL_Init(SDL_INIT_VIDEO);

    SDL_CreateWindowAndRenderer(CANVAS_SIZE_X, CANVAS_SIZE_Y, 0, &window, &renderer);

    setup_images();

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
        int running = 1;

        while (running) {
            run_game();
            /* SDL_Delay(16); */
        }
    }
#endif

    if (image != NULL) {
        SDL_DestroyTexture(image);
    }
    SDL_Quit();
    return 0;
}
