#include <stdlib.h> //exit()
#include <signal.h> //signal()
#include <stdlib.h> // malloc() free()
#include <time.h>
#include <stdbool.h>
#include <unistd.h>
#include "DEV_Config.h"
#include "GUI_Paint.h"
#include "GUI_BMPfile.h"
#include "Debug.h"
#include "../lib/e-Paper/EPD_4in26.h"
#include "globals.h"
#include "draw_background.h"
#include "draw_info.h"

#define DATE_LENGTH 25
#define TIME_LENGTH 6

UBYTE *image_buf = NULL;

void update() {
    EPD_4in26_Display_Fast(image_buf);
}

void alloc_buffer() {
    UDOUBLE image_size = ((SCREEN_WIDTH % 8 == 0)? (SCREEN_WIDTH / 8 ): (SCREEN_WIDTH / 8 + 1)) * SCREEN_HEIGHT;
    image_buf = (UBYTE *)malloc(image_size);
    if(image_buf == NULL) {
        printf("Failed to allocate memory for the image buffer...\r\n");
        exit(EXIT_ERR_ALLOC);
    }
}

void app_initialize() {
    EPD_4in26_Init();

    alloc_buffer();
    Paint_NewImage(image_buf, SCREEN_WIDTH, SCREEN_HEIGHT, 0, WHITE);
    Paint_SelectImage(image_buf);
    Paint_Clear(WHITE);
}

void app_finalize() {
    if (image_buf != NULL) {
        free(image_buf);
        image_buf = NULL;
    }
    DEV_Module_Exit();
}

void  Handler(int signo) {
    //System Exit
    printf("\r\nHandler:exit\r\n");
    DEV_Module_Exit();
    app_finalize();

    exit(0);
}

int main(void) {
    // Exception handling:ctrl + c
    signal(SIGINT, Handler);

    if(DEV_Module_Init()!=0) {
        printf("Failed to initialize e-paper display...\r\n");
        return EXIT_ERR_INIT;
    }

    app_initialize();

    draw_top_panel();
    draw_bottom_panel();
    draw_clock();
    draw_top_text("4.26inch e-Paper HAT");

    EPD_4in26_Display_Base(image_buf);
    EPD_4in26_Sleep();
    DEV_Delay_ms(2000);//important, at least 2s

    char last_date[DATE_LENGTH];
    char last_time[TIME_LENGTH];

    while (true) {

        time_t now = time(NULL);
        struct tm *tmnow = localtime(&now);
        char dnow[DATE_LENGTH];
        char tnow[TIME_LENGTH];
        strftime(dnow, sizeof(dnow), "[%V] %a %d %b %Y", tmnow);
        strftime(tnow, sizeof(tnow), "%H:%M", tmnow);

        bool refresh_date = strncmp(last_date, dnow, sizeof(last_date));
        bool refresh_time = strncmp(last_time, tnow, sizeof(last_time));

        if (refresh_date) {
            draw_bottom_panel();
            draw_bottom_text(dnow);
        }

        if (refresh_time) {
            draw_clear_time();
            draw_main_text(tnow);
        }

        strncpy(last_date, dnow, sizeof(last_date));
        strncpy(last_time, tnow, sizeof(last_time));

        if (refresh_date || refresh_time) {
            EPD_4in26_Init_Fast();
            update();
            EPD_4in26_Sleep();
        }

        usleep(200 * 1000);        
    }

    EPD_4in26_Sleep();
    DEV_Delay_ms(2000);//important, at least 2s
    app_finalize();
    return EXIT_SUCCESS;
}
