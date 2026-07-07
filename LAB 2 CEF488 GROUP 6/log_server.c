// log_server.c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <sys/stat.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include <signal.h>

#define MAX_EVENTS 20
#define BUF_SIZE 512

// Timestamp helper
void timestamp(char *buf, size_t size) {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    strftime(buf, size, "%Y-%m-%d %H:%M:%S", t);
}

// Signal handler for real-time signals
void rt_handler(int sig, siginfo_t *si, void *unused) {
    printf("Received RT signal %d with message: %s\n", sig, (char*)si->si_value.sival_ptr);
}

int main() {
    int epfd, nfds, fd1, fd2, fd3, alert_fd, control_fd;
    struct epoll_event ev, events[MAX_EVENTS];
    char buffer[BUF_SIZE];

    // Create FIFOs
    mkfifo("/tmp/fifo1", 0666);
    mkfifo("/tmp/fifo2", 0666);
    mkfifo("/tmp/fifo3", 0666);
    mkfifo("/tmp/alert_fifo", 0666);
    mkfifo("/tmp/control", 0666);

    // Open FIFOs non-blocking
    fd1 = open("/tmp/fifo1", O_RDONLY | O_NONBLOCK);
    fd2 = open("/tmp/fifo2", O_RDONLY | O_NONBLOCK);
    fd3 = open("/tmp/fifo3", O_RDONLY | O_NONBLOCK);
    alert_fd = open("/tmp/alert_fifo", O_WRONLY | O_NONBLOCK);
    control_fd = open("/tmp/control", O_RDONLY | O_NONBLOCK);

    // Create epoll instance
    epfd = epoll_create1(0);

    // Add FIFOs to epoll
    ev.events = EPOLLIN | EPOLLET;
    ev.data.fd = fd1; epoll_ctl(epfd, EPOLL_CTL_ADD, fd1, &ev);
    ev.data.fd = fd2; epoll_ctl(epfd, EPOLL_CTL_ADD, fd2, &ev);
    ev.data.fd = fd3; epoll_ctl(epfd, EPOLL_CTL_ADD, fd3, &ev);
    ev.data.fd = control_fd; epoll_ctl(epfd, EPOLL_CTL_ADD, control_fd, &ev);

    // Setup real-time signal handler (optional advanced)
    struct sigaction sa;
    sa.sa_flags = SA_SIGINFO;
    sa.sa_sigaction = rt_handler;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGRTMIN, &sa, NULL);

    printf("Server PID: %d\n", getpid());
    printf("Server running... listening on fifo1, fifo2, fifo3, and control\n");

    while (1) {
        nfds = epoll_wait(epfd, events, MAX_EVENTS, -1);
        for (int i = 0; i < nfds; i++) {
            int fd = events[i].data.fd;
            ssize_t n;
            while ((n = read(fd, buffer, sizeof(buffer)-1)) > 0) {
                buffer[n] = '\0';
                char ts[64]; timestamp(ts, sizeof(ts));

                if (fd == control_fd) {
                    // Handle dynamic FIFO addition
                    if (strncmp(buffer, "ADD ", 4) == 0) {
                        char *newfifo = buffer + 4;
                        mkfifo(newfifo, 0666);
                        int newfd = open(newfifo, O_RDONLY | O_NONBLOCK);
                        ev.events = EPOLLIN | EPOLLET;
                        ev.data.fd = newfd;
                        epoll_ctl(epfd, EPOLL_CTL_ADD, newfd, &ev);
                        printf("[%s] Added new FIFO: %s\n", ts, newfifo);
                    }
                } else {
                    // Normal log handling
                    printf("[%s] Received: %s\n", ts, buffer);
                    if (strncmp(buffer, "CRITICAL", 8) == 0) {
                        write(alert_fd, buffer, strlen(buffer));
                    }
                }
            }
        }
    }

    close(fd1); close(fd2); close(fd3);
    close(alert_fd); close(control_fd);
    close(epfd);
    return 0;
}

