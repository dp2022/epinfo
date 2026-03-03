#include <stdio.h>
#include <stdarg.h>
#include <time.h>
#include <syslog.h>
#include <errno.h>
#include <string.h>
#include "logs.h"

static FILE *log_file = NULL;

void log_open() {
    if (log_file) {
        return;
    }

    /* Open log file */
    log_file = fopen(LOG_FILE, "a");
    if (!log_file) {
        fprintf(stderr, "Warning: Could not open log file %s: %s\n", LOG_FILE, strerror(errno));
    }
};

void log_close() {
    if (log_file) {
        fclose(log_file);
    }
};


/* Write formatted message to log */
void log_message(const char *format, ...) {
    va_list args;
    time_t now;
    char time_buffer[32];
    
    time(&now);
    strftime(time_buffer, sizeof(time_buffer), "%Y-%m-%d %H:%M:%S", localtime(&now));
    
    va_start(args, format);
    
    vsyslog(LOG_INFO, format, args);

    va_end(args);
    
    if (log_file) {
        va_start(args, format);

        fprintf(log_file, "[%s] ", time_buffer);
        vfprintf(log_file, format, args);
        fprintf(log_file, "\n");
        fflush(log_file);

        va_end(args);
    }
    
}
