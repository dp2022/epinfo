#ifndef _LOGS_H_
#define _LOGS_H_

#define LOG_FILE "/var/log/epinfo.log"

void log_open();
void log_close();
void log_message(const char *format, ...);


#endif // _LOGS_H_
