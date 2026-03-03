#ifndef _DRAW_BACKGROUND_H_
#define _DRAW_BACKGROUND_H_

#include "../lib/Config/DEV_Config.h"
#include "globals.h"


struct Point {
    UWORD X;
    UWORD Y;
};

struct Rect {
    struct Point Start;
    struct Point End;
};


static const struct Rect TOP_AREA = {
    .Start.X = 1,
    .Start.Y = 1,
    .End.X = SCREEN_WIDTH - 1,
    .End.Y = BLACK_AREA_HEIGHT
};
static const struct Rect BOTTOM_AREA = {
    .Start.X = 1,
    .Start.Y = SCREEN_HEIGHT - BLACK_AREA_HEIGHT - 1,
    .End.X = SCREEN_WIDTH - 1,
    .End.Y = SCREEN_HEIGHT - 1
};


void draw_top_panel();
void draw_bottom_panel();
void draw_clock();
void draw_clear_time();

#endif
/* FILE END */
