#ifndef _DAEMONIZE_H_
#define _DAEMONIZE_H_

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <syslog.h>
#include <string.h>
#include <fcntl.h>
#include <errno.h>
#include <pwd.h>
#include <grp.h>
#include <time.h>
#include <stdarg.h>

// Configuration structure for daemon initialization
typedef struct {
    const char* daemon_name;        // Name of the daemon
    const char* pid_file_path;      // Path to PID file
    const char* log_file_path;      // Path to log file (NULL for syslog only)
    const char* working_directory;  // Working directory for daemon
    const char* run_as_user;        // Username to run daemon as (NULL for current user)
    const char* run_as_group;       // Group name to run daemon as (NULL for current group)
    int facility;                   // Syslog facility (LOG_DAEMON by default)
    mode_t umask_value;             // File creation mask
} daemon_config_t;

// Daemon state structure
typedef struct {
    pid_t pid;
    int running;
    int should_reload;
    int should_terminate;
    int owns_pid_file;
    int is_foreground;
    FILE* log_file;
    const daemon_config_t* config;
} daemon_state_t;

// Function pointer types
typedef int (*daemon_work_function_t)(daemon_state_t* state);
typedef void (*daemon_cleanup_function_t)(daemon_state_t* state);
typedef int (*daemon_reload_function_t)(daemon_state_t* state);

// Core framework functions
int daemon_initialize(const daemon_config_t* config, daemon_state_t* state);
int daemon_run(daemon_state_t* state, 
               daemon_work_function_t work_func,
               daemon_cleanup_function_t cleanup_func,
               daemon_reload_function_t reload_func);
void daemon_cleanup(daemon_state_t* state);

// Logging functions
void daemon_log(daemon_state_t* state, int priority, const char* format, ...);

// PID file management
int daemon_write_pid_file(const char* pid_file_path);
int daemon_remove_pid_file(const char* pid_file_path);
int daemon_check_running(const char* pid_file_path);

// Signal handling
void daemon_setup_signal_handlers(daemon_state_t* state);
void daemon_signal_handler(int signal_number);

// Helper functions
int daemon_drop_privileges(const char* username, const char* groupname);
int daemon_redirect_standard_streams(void);
int daemon_become_session_leader(void);

// Global state for signal handling (declared as extern)
extern daemon_state_t* global_daemon_state;

#endif // _DAEMONIZE_H_
