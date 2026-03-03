#include "daemonize.h"

// Global state for signal handling
daemon_state_t* global_daemon_state = NULL;

void daemon_signal_handler(int signal_number) {
    if (global_daemon_state == NULL) {
        return;
    }
    
    switch (signal_number) {
        case SIGTERM:
        case SIGINT:
            global_daemon_state->should_terminate = 1;
            global_daemon_state->running = 0;
            break;
        case SIGHUP:
            global_daemon_state->should_reload = 1;
            break;
        case SIGCHLD:
            // Handle child process termination
            break;
        default:
            break;
    }
}

void daemon_setup_signal_handlers(daemon_state_t* state) {
    global_daemon_state = state;
    
    struct sigaction sa;
    sa.sa_handler = daemon_signal_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGHUP, &sa, NULL);
    sigaction(SIGCHLD, &sa, NULL);
    
    // Ignore SIGPIPE
    signal(SIGPIPE, SIG_IGN);
}

int daemon_become_session_leader(void) {
    pid_t pid = fork();
    
    if (pid < 0) {
        return -1; // Fork failed
    }
    
    if (pid > 0) {
        exit(EXIT_SUCCESS); // Parent process exits
    }
    
    // Child continues
    if (setsid() < 0) {
        return -1; // Failed to become session leader
    }
    
    // Fork again to ensure daemon cannot acquire a controlling terminal
    pid = fork();
    
    if (pid < 0) {
        return -1;
    }
    
    if (pid > 0) {
        exit(EXIT_SUCCESS); // First child exits
    }
    
    return 0; // Success - we are now a daemon
}

int daemon_redirect_standard_streams(void) {
    int fd;
    
    // Close standard file descriptors
    close(STDIN_FILENO);
    close(STDOUT_FILENO);
    close(STDERR_FILENO);
    
    // Redirect to /dev/null
    fd = open("/dev/null", O_RDWR);
    if (fd != STDIN_FILENO) {
        return -1;
    }
    
    if (dup2(STDIN_FILENO, STDOUT_FILENO) != STDOUT_FILENO) {
        return -1;
    }
    
    if (dup2(STDIN_FILENO, STDERR_FILENO) != STDERR_FILENO) {
        return -1;
    }
    
    return 0;
}

int daemon_drop_privileges(const char* username, const char* groupname) {
    struct passwd* pwd = NULL;
    struct group* grp = NULL;
    
    if (groupname != NULL) {
        grp = getgrnam(groupname);
        if (grp == NULL) {
            syslog(LOG_ERR, "Group '%s' not found", groupname);
            return -1;
        }
        
        if (setgid(grp->gr_gid) != 0) {
            syslog(LOG_ERR, "Failed to set group ID: %s", strerror(errno));
            return -1;
        }
    }
    
    if (username != NULL) {
        pwd = getpwnam(username);
        if (pwd == NULL) {
            syslog(LOG_ERR, "User '%s' not found", username);
            return -1;
        }
        
        if (setuid(pwd->pw_uid) != 0) {
            syslog(LOG_ERR, "Failed to set user ID: %s", strerror(errno));
            return -1;
        }
    }
    
    return 0;
}

int daemon_write_pid_file(const char* pid_file_path) {
    FILE* pid_file;
    
    if (pid_file_path == NULL) {
        return 0; // No PID file requested
    }
    
    pid_file = fopen(pid_file_path, "w");
    if (pid_file == NULL) {
        syslog(LOG_ERR, "Failed to create PID file '%s': %s", 
               pid_file_path, strerror(errno));
        return -1;
    }
    
    fprintf(pid_file, "%d\n", getpid());
    fclose(pid_file);
    
    return 0;
}

int daemon_remove_pid_file(const char* pid_file_path) {
    if (pid_file_path == NULL) {
        return 0;
    }
    
    if (unlink(pid_file_path) != 0 && errno != ENOENT) {
        syslog(LOG_WARNING, "Failed to remove PID file '%s': %s", 
               pid_file_path, strerror(errno));
        return -1;
    }
    
    return 0;
}

int daemon_check_running(const char* pid_file_path) {
    FILE* pid_file;
    pid_t pid;
    
    if (pid_file_path == NULL) {
        return 0; // No PID file to check
    }
    
    pid_file = fopen(pid_file_path, "r");
    if (pid_file == NULL) {
        return 0; // No PID file exists
    }
    
    if (fscanf(pid_file, "%d", &pid) != 1) {
        fclose(pid_file);
        return 0; // Invalid PID file
    }
    
    fclose(pid_file);
    
    // Check if process is still running
    if (kill(pid, 0) == 0) {
        return 1; // Process is running
    }
    
    // Process not running, remove stale PID file
    daemon_remove_pid_file(pid_file_path);
    return 0;
}

void daemon_log(daemon_state_t* state, int priority, const char* format, ...) {
    va_list args;
    time_t now;
    char timestamp[64];
    
    // Log to syslog
    va_start(args, format);
    vsyslog(priority, format, args);
    va_end(args);
    

    // Also log to file if specified
    if (state != NULL && state->log_file != NULL) {
        va_start(args, format);

        time(&now);
        strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", localtime(&now));

        fprintf(state->log_file, "[%s] ", timestamp);
        vfprintf(state->log_file, format, args);
        fprintf(state->log_file, "\n");
        fflush(state->log_file);

        va_end(args);
    }
    
}

int daemon_initialize(const daemon_config_t* config, daemon_state_t* state) {
    if (config == NULL || state == NULL) {
        return -1;
    }
    
    // Initialize state structure BEFORE forking
    memset(state, 0, sizeof(daemon_state_t));
    state->config = config;
    state->running = 1;
    state->should_reload = 0;
    state->should_terminate = 0;
    state->owns_pid_file = 0;
    state->is_foreground = 0;
    
    // Check if daemon is already running
    if (daemon_check_running(config->pid_file_path)) {
        fprintf(stderr, "Daemon '%s' is already running\n", config->daemon_name);
        return -1;
    }
    
    // Open syslog
    openlog(config->daemon_name, LOG_PID | LOG_NDELAY, config->facility);
    
    // Become a daemon
    if (daemon_become_session_leader() != 0) {
        syslog(LOG_ERR, "Failed to become session leader");
        return -1;
    }
    
    // Re-initialize state after forking to ensure consistency
    state->running = 1;
    state->should_reload = 0;
    state->should_terminate = 0;
    
    // Change working directory
    if (config->working_directory != NULL) {
        if (chdir(config->working_directory) != 0) {
            syslog(LOG_ERR, "Failed to change working directory to '%s': %s", 
                   config->working_directory, strerror(errno));
            return -1;
        }
    } else {
        chdir("/"); // Default to root directory
    }
    
    // Set file creation mask
    umask(config->umask_value);
    
    // Redirect standard streams
    if (daemon_redirect_standard_streams() != 0) {
        syslog(LOG_ERR, "Failed to redirect standard streams");
        return -1;
    }
    
    // Drop privileges if requested
    if (daemon_drop_privileges(config->run_as_user, config->run_as_group) != 0) {
        return -1;
    }
    
    // Open log file if specified
    if (config->log_file_path != NULL) {
        state->log_file = fopen(config->log_file_path, "a");
        if (state->log_file == NULL) {
            syslog(LOG_WARNING, "Failed to open log file '%s': %s", 
                   config->log_file_path, strerror(errno));
        }
    }
    
    // Write PID file
    if (daemon_write_pid_file(config->pid_file_path) != 0) {
        return -1;
    }
    state->owns_pid_file = 1;
    
    state->pid = getpid();
    
    // Setup signal handlers
    daemon_setup_signal_handlers(state);
    
    syslog(LOG_INFO, "Daemon '%s' started with PID %d", config->daemon_name, state->pid);
    daemon_log(state, LOG_INFO, "Daemon initialized successfully");
    
    return 0;
}

int daemon_run(daemon_state_t* state, 
               daemon_work_function_t work_func,
               daemon_cleanup_function_t cleanup_func,
               daemon_reload_function_t reload_func) {
    
    if (state == NULL || work_func == NULL) {
        return -1;
    }
    
    daemon_log(state, LOG_INFO, "Entering main loop");
    
    // Main daemon loop
    while (state->running) {
        // Check for reload signal
        if (state->should_reload) {
            daemon_log(state, LOG_INFO, "Received reload signal");
            
            if (reload_func != NULL) {
                if (reload_func(state) != 0) {
                    daemon_log(state, LOG_ERR, "Reload function failed");
                }
            }
            
            state->should_reload = 0;
        }
        
        // Execute main work function
        if (work_func(state) != 0) {
            daemon_log(state, LOG_ERR, "Work function returned non-zero status; stopping");
            break;
        }
        
        // Check for termination signal
        if (state->should_terminate) {
            daemon_log(state, LOG_INFO, "Received termination signal");
            break;
        }
    }
    
    daemon_log(state, LOG_INFO, "Main loop exited");
    
    // Cleanup
    if (cleanup_func != NULL) {
        cleanup_func(state);
    }
    
    daemon_cleanup(state);
    
    return 0;
}

void daemon_cleanup(daemon_state_t* state) {
    if (state == NULL) {
        return;
    }
    
    daemon_log(state, LOG_INFO, "Cleaning up daemon resources");
    
    // Remove PID file only if we created it (daemon mode)
    if (state->owns_pid_file) {
        daemon_remove_pid_file(state->config->pid_file_path);
    }
    
    // Close log file
    if (state->log_file != NULL) {
        fclose(state->log_file);
        state->log_file = NULL;
    }
    
    // Close syslog
    closelog();
    
    syslog(LOG_INFO, "Daemon '%s' shutdown complete", state->config->daemon_name);
}
