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
#include <sys/wait.h>
#include <sys/resource.h>
#include <sys/file.h>

volatile sig_atomic_t running = 1;
pid_t child_pid;
int pipe1[2], pipe2[2]; // parent->child, child->parent
FILE *logfile;

void handle_signal(int sig) {
    if (sig == SIGTERM || sig == SIGINT) {
        running = 0;
        fprintf(logfile, "Daemon shutting down (signal %d)\n", sig);
        fflush(logfile);
    } else if (sig == SIGCHLD) {
        while (waitpid(-1, NULL, WNOHANG) > 0);
    }
}

void daemonize() {
    pid_t pid = fork();
    if (pid < 0) exit(EXIT_FAILURE);
    if (pid > 0) exit(EXIT_SUCCESS);

    setsid();
    chdir("/");
    umask(0);

    for (int fd = 0; fd < sysconf(_SC_OPEN_MAX); fd++) close(fd);

    // Open custom log file
    logfile = fopen("/tmp/mydaemon.log", "a+");
    if(!logfile) exit(EXIT_FAILURE);
}

int main() {
    daemonize();

    // PID file with lock
    int pid_fd = open("/tmp/mydaemon.pid", O_RDWR|O_CREAT, 0640);
    if (pid_fd < 0) {
        fprintf(logfile, "Cannot open PID file");
        exit(EXIT_FAILURE);
    }
    if (flock(pid_fd, LOCK_EX|LOCK_NB) < 0) {
        fprintf(logfile, "Daemon already running\n");
        exit(EXIT_FAILURE);
    }
    dprintf(pid_fd, "%d\n", getpid());

    // Setup signals
    struct sigaction sa;
    sa.sa_handler = handle_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGCHLD, &sa, NULL);

    // Resource limit simulation
//    struct rlimit rl;
//    rl.rlim_cur = 1; rl.rlim_max = 1;
//    setrlimit(RLIMIT_NPROC, &rl);

    // Create pipes
    if (pipe(pipe1) < 0 || pipe(pipe2) < 0) {
        fprintf(logfile, "Pipe creation failed\n");
        exit(EXIT_FAILURE);
    }

    child_pid = fork();
    if (child_pid < 0) {
        fprintf(logfile, "Fork failed: %s\n", strerror(errno));
        exit(EXIT_FAILURE);
    }

    if (child_pid == 0) {
        // Child process
        close(pipe1[1]); // close write end
        close(pipe2[0]); // close read end

        fcntl(pipe1[0], F_SETFL, O_NONBLOCK);

        int sum = 0, num;
        while (1) {
            ssize_t r = read(pipe1[0], &num, sizeof(int));
            if (r > 0) {
                sum += num;
                write(pipe2[1], &sum, sizeof(int));
            } else if (r < 0 && errno == EAGAIN) {
                usleep(100000); // do other work
            } else if (r == 0) break; // EOF
        }
        exit(EXIT_SUCCESS);
    } else {
        // Parent daemon
        close(pipe1[0]);
        close(pipe2[1]);

        fcntl(pipe1[1], F_SETFL, O_NONBLOCK);
        fcntl(pipe2[0], F_SETFL, O_NONBLOCK);

        int num = 1, result;
        while (running) {
            write(pipe1[1], &num, sizeof(int));
            num++;
            sleep(1);

            ssize_t r = read(pipe2[0], &result, sizeof(int));
            if (r > 0) {
                fprintf(logfile, "Received sum: %d\n", result);
                fflush(logfile);
            } else if (r < 0 && errno == EAGAIN) {
                // no data yet
            }
        }

        // Cleanup
        kill(child_pid, SIGTERM);
        waitpid(child_pid, NULL, 0);
        unlink("/tmp/mydaemon.pid");
        fclose(logfile);
        exit(EXIT_SUCCESS);
    }
}

