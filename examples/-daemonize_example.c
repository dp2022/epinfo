#include "daemon_framework.h"

// Custom data structure extending daemon state
typedef struct {
    daemon_state_t base;    // Must be first member for proper casting
    int counter;
    int max_iterations;
    char config_file_path[256];
} example_daemon_data_t;

int example_work_function(daemon_state_t* state) {
    example_daemon_data_t* data = (example_daemon_data_t*)state;
    
    // Simulate some work
    data->counter++;
    
    daemon_log(state, LOG_INFO, "Work iteration %d completed", data->counter);
    
    // Simulate work by sleeping
    sleep(5);
    
    // Example termination condition
    if (data->max_iterations > 0 && data->counter >= data->max_iterations) {
        daemon_log(state, LOG_INFO, "Maximum iterations reached, terminating");
        state->running = 0;
    }
    
    return 0;
}

void example_cleanup_function(daemon_state_t* state) {
    example_daemon_data_t* data = (example_daemon_data_t*)state;
    
    daemon_log(state, LOG_INFO, "Cleanup: processed %d iterations", data->counter);
    
    // Perform any necessary cleanup here
    // Free resources, close connections, save state, etc.
    
    // Example: save counter to a file
    if (strlen(data->config_file_path) > 0) {
        FILE* config_file = fopen(data->config_file_path, "w");
        if (config_file != NULL) {
            fprintf(config_file, "last_counter=%d\n", data->counter);
            fclose(config_file);
            daemon_log(state, LOG_INFO, "Saved counter to config file");
        }
    }
}

int example_reload_function(daemon_state_t* state) {
    example_daemon_data_t* data = (example_daemon_data_t*)state;
    
    daemon_log(state, LOG_INFO, "Reloading configuration");
    
    // Example: reload configuration from file
    if (strlen(data->config_file_path) > 0) {
        FILE* config_file = fopen(data->config_file_path, "r");
        if (config_file != NULL) {
            char line[256];
            while (fgets(line, sizeof(line), config_file) != NULL) {
                int value;
                if (sscanf(line, "max_iterations=%d", &value) == 1) {
                    data->max_iterations = value;
                    daemon_log(state, LOG_INFO, "Updated max_iterations to %d", value);
                } else if (sscanf(line, "last_counter=%d", &value) == 1) {
                    data->counter = value;
                    daemon_log(state, LOG_INFO, "Restored counter to %d", value);
                }
            }
            fclose(config_file);
        }
    }
    
    return 0;
}

void print_usage(const char* program_name) {
    printf("Usage: %s [options]\n", program_name);
    printf("Options:\n");
    printf("  -h, --help          Show this help message\n");
    printf("  -f, --foreground    Run in foreground (don't daemonize)\n");
    printf("  -c, --config FILE   Configuration file path\n");
    printf("  -p, --pidfile FILE  PID file path\n");
    printf("  -l, --logfile FILE  Log file path\n");
    printf("  -u, --user USER     Run as specified user\n");
    printf("  -g, --group GROUP   Run as specified group\n");
    printf("  --max-iter N        Run for maximum N iterations\n");
    printf("\n");
    printf("Signals:\n");
    printf("  SIGTERM, SIGINT     Graceful shutdown\n");
    printf("  SIGHUP              Reload configuration\n");
}

int main(int argc, char* argv[]) {
    daemon_config_t config = {
        .daemon_name = "example_daemon",
        .pid_file_path = "/var/run/example_daemon.pid",
        .log_file_path = "/var/log/example_daemon.log",
        .working_directory = "/",
        .run_as_user = NULL,
        .run_as_group = NULL,
        .facility = LOG_DAEMON,
        .umask_value = 027
    };
    
    example_daemon_data_t daemon_data = {
        .counter = 0,
        .max_iterations = 0,  // Run indefinitely by default
        .config_file_path = {0}
    };
    
    int foreground_mode = 0;
    
    // Parse command line arguments
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            print_usage(argv[0]);
            return EXIT_SUCCESS;
        } else if (strcmp(argv[i], "--foreground") == 0 || strcmp(argv[i], "-f") == 0) {
            foreground_mode = 1;
        } else if ((strcmp(argv[i], "--config") == 0 || strcmp(argv[i], "-c") == 0) && i + 1 < argc) {
            strncpy(daemon_data.config_file_path, argv[++i], sizeof(daemon_data.config_file_path) - 1);
            daemon_data.config_file_path[sizeof(daemon_data.config_file_path) - 1] = '\0';
        } else if ((strcmp(argv[i], "--pidfile") == 0 || strcmp(argv[i], "-p") == 0) && i + 1 < argc) {
            config.pid_file_path = argv[++i];
        } else if ((strcmp(argv[i], "--logfile") == 0 || strcmp(argv[i], "-l") == 0) && i + 1 < argc) {
            config.log_file_path = argv[++i];
        } else if ((strcmp(argv[i], "--user") == 0 || strcmp(argv[i], "-u") == 0) && i + 1 < argc) {
            config.run_as_user = argv[++i];
        } else if ((strcmp(argv[i], "--group") == 0 || strcmp(argv[i], "-g") == 0) && i + 1 < argc) {
            config.run_as_group = argv[++i];
        } else if (strcmp(argv[i], "--max-iter") == 0 && i + 1 < argc) {
            daemon_data.max_iterations = atoi(argv[++i]);
        } else {
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            print_usage(argv[0]);
            return EXIT_FAILURE;
        }
    }
    
    // Load configuration from file if specified
    if (strlen(daemon_data.config_file_path) > 0) {
        FILE* config_file = fopen(daemon_data.config_file_path, "r");
        if (config_file != NULL) {
            char line[256];
            while (fgets(line, sizeof(line), config_file) != NULL) {
                int value;
                if (sscanf(line, "max_iterations=%d", &value) == 1) {
                    daemon_data.max_iterations = value;
                } else if (sscanf(line, "last_counter=%d", &value) == 1) {
                    daemon_data.counter = value;
                }
            }
            fclose(config_file);
        }
    }
    
    if (foreground_mode) {
        printf("Starting %s in foreground mode\n", config.daemon_name);
        printf("Press Ctrl+C to stop\n");
        
        // Initialize basic state without daemonizing
        memset(&daemon_data.base, 0, sizeof(daemon_state_t));
        daemon_data.base.config = &config;
        daemon_data.base.running = 1;
        daemon_data.base.should_reload = 0;
        daemon_data.base.should_terminate = 0;
        
        // Open syslog and log file
        openlog(config.daemon_name, LOG_PID | LOG_NDELAY | LOG_PERROR, config.facility);
        if (config.log_file_path != NULL) {
            daemon_data.base.log_file = fopen(config.log_file_path, "a");
        }
        
        // Setup signal handlers
        daemon_setup_signal_handlers(&daemon_data.base);
        
        // Run main loop
        daemon_run(&daemon_data.base,
                  example_work_function,
                  example_cleanup_function,
                  example_reload_function);
        
    } else {
        // Normal daemon mode
        if (daemon_initialize(&config, &daemon_data.base) != 0) {
            fprintf(stderr, "Failed to initialize daemon\n");
            return EXIT_FAILURE;
        }
        
        // Run daemon
        int result = daemon_run(&daemon_data.base,
                               example_work_function,
                               example_cleanup_function,
                               example_reload_function);
        
        return (result == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    
    return EXIT_SUCCESS;
}