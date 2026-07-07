#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <syslog.h>
#include <string.h>
#include <errno.h>

volatile sig_atomic_t running = 1;

void handle_signal(int sig) {
    if (sig == SIGTERM || sig == SIGINT) {
        running = 0;
    }
}

int main() {
    pid_t pid = fork();
    if (pid < 0) exit(EXIT_FAILURE);
    if (pid > 0) exit(EXIT_SUCCESS);

    setsid();
    chdir("/");
    umask(0);

    for (int fd = 0; fd < sysconf(_SC_OPEN_MAX); fd++) close(fd);

    openlog("lab1_daemon", LOG_PID, LOG_DAEMON);

    struct sigaction sa;
    sa.sa_handler = handle_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGINT, &sa, NULL);

    while (running) {
        syslog(LOG_INFO, "Daemon running...");
        sleep(2);
    }

    syslog(LOG_INFO, "Daemon shutting down.");
    closelog();
    exit(EXIT_SUCCESS);
}
