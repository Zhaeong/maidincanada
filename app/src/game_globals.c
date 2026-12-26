#include "game_globals.h"
#include "level_0_title.h"

Uint64 frame_start = 0;
Uint64 last_frame_start = 0;
Uint64 time_since_draw = 0;
Uint8 g_fade_alpha = 255;

int g_current_level = GAME_LEVEL_TITLE;

const struct g_level_op level_table[GAME_LEVEL_COUNT] = {
    /* LEVEL 0 Title */
    { level_0_init,
      level_0_event,
      level_0_update,
      level_0_draw }
};