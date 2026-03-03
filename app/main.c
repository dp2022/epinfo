#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <stdbool.h>
#include <errno.h>
#include <syslog.h>
#include "DEV_Config.h"
#include "GUI_Paint.h"
#include "GUI_BMPfile.h"
#include "EPD_4in26.h"
#include "globals.h"
#include "draw_background.h"
#include "draw_info.h"
#include "daemonize.h"

#define DATE_LENGTH 50
#define TIME_LENGTH 6
#define CLOCK_TICK_SECONDS 1
#define CLOCK_LEAD_SECONDS 1

static void print_usage(const char* prog_name) {
    printf("Usage: %s [--foreground|-f] [--help|-h]\n", prog_name);
}


typedef struct {
    daemon_state_t base;    // Must be first member for proper casting
    char last_date[DATE_LENGTH];
    char last_time[TIME_LENGTH];
    int last_full_hour;
} clock_data_t;


UBYTE *image_buf = NULL;
clock_data_t daemon_data;


int clock_initialize(clock_data_t* state) {
    UDOUBLE image_size = ((SCREEN_WIDTH % 8 == 0)? (SCREEN_WIDTH / 8 ): (SCREEN_WIDTH / 8 + 1)) * SCREEN_HEIGHT;
    image_buf = (UBYTE *)malloc(image_size);
    if (image_buf == NULL) {
        daemon_log(&state->base, LOG_ERR, "Failed to allocate memory for the image buffer");
        return EXIT_ERR_ALLOC;
    }

    if (DEV_Module_Init() != 0) {
        daemon_log(&state->base, LOG_ERR, "Failed to initialize e-paper display");
        free(image_buf);
        image_buf = NULL;
        return EXIT_ERR_INIT;
    }

    EPD_4in26_Init();

    Paint_NewImage(image_buf, SCREEN_WIDTH, SCREEN_HEIGHT, 0, WHITE);
    Paint_SelectImage(image_buf);
    Paint_Clear(WHITE);

    draw_top_panel();
    draw_bottom_panel();
    draw_clock();
    draw_top_text("4.26inch e-Paper HAT");

    time_t now = time(NULL) + CLOCK_LEAD_SECONDS;
    struct tm *tmnow = localtime(&now);
    char dnow[DATE_LENGTH];
    char tnow[TIME_LENGTH];
    strftime(dnow, sizeof(dnow), "[%V] %a %d %b %Y", tmnow);
    strftime(tnow, sizeof(tnow), "%H:%M", tmnow);

    draw_bottom_text(dnow);
    draw_clear_time();
    draw_main_text(tnow);

    strncpy(state->last_date, dnow, sizeof(state->last_date) - 1);
    state->last_date[sizeof(state->last_date) - 1] = '\0';
    strncpy(state->last_time, tnow, sizeof(state->last_time) - 1);
    state->last_time[sizeof(state->last_time) - 1] = '\0';

    EPD_4in26_Display_Base(image_buf);
    EPD_4in26_Sleep();
    DEV_Delay_ms(2000);//important, at least 2s

    state->last_full_hour = tmnow->tm_hour;

    daemon_log(&state->base, LOG_INFO, "e-Paper clock initialized");
    return 0;
};


int clock_main(daemon_state_t* state) {
    clock_data_t* data = (clock_data_t*)state;
    daemon_log(state, LOG_DEBUG, "Clock tick");
    time_t now = time(NULL) + CLOCK_LEAD_SECONDS;
    struct tm *tmnow = localtime(&now);
    char dnow[DATE_LENGTH];
    char tnow[TIME_LENGTH];
    strftime(dnow, sizeof(dnow), "[%V] %a %d %b %Y", tmnow);
    strftime(tnow, sizeof(tnow), "%H:%M", tmnow);

    bool refresh_date = strncmp(data->last_date, dnow, sizeof(dnow)) != 0;
    bool refresh_time = strncmp(data->last_time, tnow, sizeof(tnow)) != 0;

    strncpy(data->last_date, dnow, sizeof(data->last_date) - 1);
    data->last_date[sizeof(data->last_date) - 1] = '\0';
    strncpy(data->last_time, tnow, sizeof(data->last_time) - 1);
    data->last_time[sizeof(data->last_time) - 1] = '\0';

    bool is_top_of_hour = (tmnow->tm_min == 0);
    bool need_full_refresh = refresh_date || (is_top_of_hour && data->last_full_hour != tmnow->tm_hour);
    bool should_update_text = refresh_date || refresh_time;

    if (refresh_date) {
        draw_bottom_panel();
        draw_bottom_text(dnow);
    }

    if (refresh_time) {
        draw_clear_time();
        draw_main_text(tnow);
    }

    if (need_full_refresh || should_update_text) {
        if (need_full_refresh) {
            EPD_4in26_Init();
            EPD_4in26_Display(image_buf);
            data->last_full_hour = tmnow->tm_hour;
        } else {
            EPD_4in26_Init_Fast();
            EPD_4in26_Display_Fast(image_buf);
        }
        EPD_4in26_Sleep();
        // Uncomment next line for troubleshooting
        daemon_log(state, LOG_DEBUG, "Updated display: date=%s time=%s", dnow, tnow);
    }

    sleep(CLOCK_TICK_SECONDS);
    return 0;
};


void clock_cleanup(daemon_state_t* state) {
    EPD_4in26_Sleep();
    DEV_Delay_ms(2000);//important, at least 2s

    if (image_buf != NULL) {
        free(image_buf);
        image_buf = NULL;
    }
    DEV_Module_Exit();

    daemon_log(state, LOG_INFO, "e-Paper clock stopped");
};


int main(int argc, char* argv[]) {
    bool foreground = false;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--foreground") == 0 || strcmp(argv[i], "-f") == 0) {
            foreground = true;
        } else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            print_usage(argv[0]);
            return EXIT_SUCCESS;
        } else {
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            print_usage(argv[0]);
            return EXIT_FAILURE;
        }
    }

    daemon_config_t config = {
        .daemon_name = "epclock",
        .pid_file_path = "/var/run/epclock.pid",
        .log_file_path = "/var/log/epclock.log",
        .working_directory = "/",
        .run_as_user = "root",
        .run_as_group = "root",
        .facility = LOG_DAEMON,
        .umask_value = 022
    };

    if (!foreground) {
        // Normal daemon mode
        if (daemon_initialize(&config, &daemon_data.base) != 0) {
            fprintf(stderr, "Failed to initialize daemon mode\n");
            return EXIT_FAILURE;
        }
    } else {
        memset(&daemon_data, 0, sizeof(clock_data_t));
        daemon_data.base.config = &config;
        daemon_data.base.running = 1;
        daemon_data.base.should_reload = 0;
        daemon_data.base.should_terminate = 0;
        daemon_data.base.pid = getpid();
        daemon_data.base.is_foreground = 1;
        openlog(config.daemon_name, LOG_PID | LOG_NDELAY, config.facility);
        daemon_setup_signal_handlers(&daemon_data.base);

        if (config.log_file_path != NULL) {
            daemon_data.base.log_file = fopen(config.log_file_path, "a");
            if (daemon_data.base.log_file == NULL) {
                syslog(LOG_WARNING, "Failed to open log file '%s': %s",
                       config.log_file_path, strerror(errno));
            }
        }
    }

    if (clock_initialize(&daemon_data) != 0) {
        daemon_log(&daemon_data.base, LOG_ERR, "Failed to initialize e-Paper display\n");
        daemon_cleanup(&daemon_data.base);
        return EXIT_FAILURE;
    }

    // Run daemon
    int result = daemon_run(&daemon_data.base,
                            clock_main,
                            clock_cleanup,
                            NULL);
    
    return (result == 0) ? EXIT_SUCCESS : EXIT_FAILURE;


}
