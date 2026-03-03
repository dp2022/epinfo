#include "draw_background.h"
#include "globals.h"
#include "../lib/GUI/GUI_Paint.h"
#include "ImageData.h"

void draw_top_panel() {
    Paint_DrawRectangle(
        TOP_AREA.Start.X,
        TOP_AREA.Start.Y,
        TOP_AREA.End.X,
        TOP_AREA.End.Y,
        BLACK,
        DOT_PIXEL_1X1,
        DRAW_FILL_FULL
    );
};

void draw_bottom_panel() {
    Paint_DrawRectangle(
        BOTTOM_AREA.Start.X,
        BOTTOM_AREA.Start.Y,
        BOTTOM_AREA.End.X,
        BOTTOM_AREA.End.Y,
        BLACK,
        DOT_PIXEL_1X1,
        DRAW_FILL_FULL
    );
};

void draw_clock() {
    Paint_DrawBitMapXY(
        gImage_clock,
        gImage_clock_W,
        gImage_clock_H,
        CLOCK_MARGIN,
        TOP_AREA.End.Y + (BOTTOM_AREA.Start.Y - TOP_AREA.End.Y - gImage_clock_H) / 2
    );
};

void draw_clear_time() {
    Paint_ClearWindows(
        gImage_clock_W + 2 * CLOCK_MARGIN,
        TOP_AREA.End.Y + 10,
        SCREEN_WIDTH - 10,
        BOTTOM_AREA.Start.Y - 10,
        WHITE
    );
};
