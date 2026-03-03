#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>
#include <string.h>
#include "../app/daemonize.h"

#define ASSERT_TRUE(expr, msg) do { \
    if (!(expr)) { \
        fprintf(stderr, "[FAIL] %s:%d: %s\n", __FILE__, __LINE__, msg); \
        return 1; \
    } \
} while (0)

static int file_exists(const char* path) {
    struct stat st;
    return stat(path, &st) == 0;
}

static int test_write_and_remove_pid_file(void) {
    char path[] = "/tmp/epclock-pid-XXXXXX";
    int fd = mkstemp(path);
    if (fd == -1) {
        fprintf(stderr, "[FAIL] mkstemp failed: %s\n", strerror(errno));
        return 1;
    }
    close(fd);
    unlink(path); // we only needed a unique path

    ASSERT_TRUE(daemon_write_pid_file(path) == 0, "daemon_write_pid_file should succeed");
    ASSERT_TRUE(file_exists(path), "PID file should exist after write");
    ASSERT_TRUE(daemon_remove_pid_file(path) == 0, "daemon_remove_pid_file should succeed");
    ASSERT_TRUE(!file_exists(path), "PID file should be removed");
    return 0;
}

static int test_check_running_detects_live_pid(void) {
    char path[] = "/tmp/epclock-pid-XXXXXX";
    int fd = mkstemp(path);
    if (fd == -1) {
        fprintf(stderr, "[FAIL] mkstemp failed: %s\n", strerror(errno));
        return 1;
    }
    dprintf(fd, "%d\n", getpid());
    close(fd);

    int running = daemon_check_running(path);
    daemon_remove_pid_file(path); // cleanup if it exists
    ASSERT_TRUE(running == 1, "daemon_check_running should detect current process");
    return 0;
}

static int test_check_running_removes_stale_pid(void) {
    char path[] = "/tmp/epclock-pid-XXXXXX";
    int fd = mkstemp(path);
    if (fd == -1) {
        fprintf(stderr, "[FAIL] mkstemp failed: %s\n", strerror(errno));
        return 1;
    }
    // Pick a high pid that is unlikely to exist
    dprintf(fd, "%d\n", 999999);
    close(fd);

    int running = daemon_check_running(path);
    ASSERT_TRUE(running == 0, "daemon_check_running should report not running for stale PID");
    ASSERT_TRUE(!file_exists(path), "daemon_check_running should remove stale PID file");
    return 0;
}

int main(void) {
    int failures = 0;
    failures += test_write_and_remove_pid_file();
    failures += test_check_running_detects_live_pid();
    failures += test_check_running_removes_stale_pid();

    if (failures == 0) {
        printf("All daemonize tests passed.\n");
    } else {
        printf("%d test(s) failed.\n", failures);
    }
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
