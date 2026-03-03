#include "draw_info.h"
#include "../lib/GUI/GUI_Paint.h"
#include "draw_background.h"
#include "../lib/Fonts/fonts.h"
#include "ImageData.h"


void draw_top_text(char text[]) {
    UWORD Multiplier = 2;
    UWORD TextWidth = Paint_GetStringWidth(text, &Font24, Multiplier);
    UWORD TextHeight = Paint_GetStringHeight(&Font24, Multiplier);

    UWORD TextPosY = TOP_AREA.Start.Y + (TOP_AREA.End.Y - TOP_AREA.Start.Y - TextHeight) / 2;
    UWORD TextPosX = TOP_AREA.Start.X + (TOP_AREA.End.X - TOP_AREA.Start.X - TextWidth) / 2;

    Paint_DrawString(
        TextPosX,
        TextPosY,
        text,
        &Font24,
        BLACK,
        WHITE,
        Multiplier
    );
};

void draw_bottom_text(char text[]) {
    UWORD Multiplier = 2;
    UWORD TextWidth = Paint_GetStringWidth(text, &Font24, Multiplier);
    UWORD TextHeight = Paint_GetStringHeight(&Font24, Multiplier);

    UWORD TextPosY = BOTTOM_AREA.Start.Y + (BOTTOM_AREA.End.Y - BOTTOM_AREA.Start.Y - TextHeight) / 2;
    UWORD TextPosX = BOTTOM_AREA.Start.X + (BOTTOM_AREA.End.X - BOTTOM_AREA.Start.X - TextWidth) / 2;

    Paint_DrawString(
        TextPosX,
        TextPosY,
        text,
        &Font24,
        BLACK,
        WHITE,
        Multiplier
    );
};

void draw_main_text(char text[]) {
    UWORD Multiplier = 1;
    UWORD TextWidth = Paint_GetStringWidth(text, &FontDigits40, Multiplier);
    UWORD TextHeight = Paint_GetStringHeight(&FontDigits40, Multiplier);
    UWORD TextPosY = TOP_AREA.End.Y + (BOTTOM_AREA.Start.Y - TOP_AREA.End.Y - TextHeight) / 2;
    UWORD TextPosX = gImage_clock_W + CLOCK_MARGIN;
    TextPosX = TextPosX + (SCREEN_WIDTH - TextPosX - TextWidth) / 2;

    Paint_DrawString(
        TextPosX,
        TextPosY,
        text,
        &FontDigits40,
        WHITE,
        BLACK,
        Multiplier
    );
};
