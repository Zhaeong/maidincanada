#ifndef GAMEGLOBAlS_H
#define GAMEGLOBAlS_H

#ifdef __EMSCRIPTEN__
#include <SDL2/SDL.h>
#include <emscripten.h>
#else
#define SDL_MAIN_HANDLED   /* keep our own main(); no SDL2main glue needed */
#include <SDL.h>
#endif

/* GLOBAL Variables*/
#define CANVAS_SIZE_X 640
#define CANVAS_SIZE_Y 480
#define SQUARE_SIZE 128

/* frametime, 60FPS ~= 16ms per frame*/
#define FRAME_TIME 16

/* Declarations only: no storage is created here 
   Note, avoid definitions in headers, since then every file that includes header will get its own definition
   only define in the .c file associated with this header
   Only use extern, and don't initialize the extern
*/
extern Uint64 frame_start;
extern Uint64 last_frame_start;
extern Uint64 time_since_draw;

extern Uint8 g_is_fade_in;
extern Uint8 g_fade_alpha;

/* Each level has shared functions that the main game loop will use */

extern int g_current_level;

/* if next level is not same as current level, then after fade_alpha == 255 initiate level transition*/
extern int g_next_level;

enum {
    GAME_LEVEL_TITLE = 0,
    GAME_LEVEL_1 = 1,
    GAME_LEVEL_COUNT
};

/* defining the function pointer type*/
typedef void (*LevelInitFn)(SDL_Renderer *rend);
typedef void (*LevelEventFn)(const SDL_Event *event);
typedef void (*LevelDrawFn)(SDL_Renderer *rend, int mouse_x, int mouse_y);

struct g_level_op {
    LevelInitFn init;
    LevelEventFn on_event;
    LevelDrawFn draw;
};

extern const struct g_level_op level_table[GAME_LEVEL_COUNT];

#endif /* GAMEGLOBAlS_H */



