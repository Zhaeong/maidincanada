#include "game_globals.h"
#include "level_0_title.h"
#include "level_1.h"

Uint64 frame_start = 0;
Uint64 last_frame_start = 0;
Uint64 time_since_draw = 0;

Uint8 g_is_fade_in = 1;
Uint8 g_fade_alpha = 255;

int g_current_level = GAME_LEVEL_TITLE;
int g_next_level = GAME_LEVEL_TITLE;

const struct g_level_op level_table[GAME_LEVEL_COUNT] = {
    /* LEVEL 0 Title */
    { level_0_init,
      level_0_event,
      level_0_draw },
    /* LEVEL 1 Intro */
    { level_1_init,
      level_1_event,
      level_1_draw },
};