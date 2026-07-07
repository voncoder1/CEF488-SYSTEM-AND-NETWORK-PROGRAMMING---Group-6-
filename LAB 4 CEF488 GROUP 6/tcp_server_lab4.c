#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/epoll.h>
#include "protocol.h"

#define MAX_EVENTS 1000

int main() {
    int server_fd, client_fd, epfd;
    struct sockaddr_in address;
    socklen_t addrlen = sizeof(address);
    char buffer[BUF_SIZE];
    struct epoll_event ev, events[MAX_EVENTS];

    // Create server socket
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) { perror("socket"); exit(EXIT_FAILURE); }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
        perror("bind"); exit(EXIT_FAILURE);
    }

    if (listen(server_fd, 512) < 0) { perror("listen"); exit(EXIT_FAILURE); }

    printf("High-performance server listening on port %d...\n", PORT);

    // Create epoll instance
    epfd = epoll_create1(0);
    if (epfd < 0) { perror("epoll_create1"); exit(EXIT_FAILURE); }

    ev.events = EPOLLIN;
    ev.data.fd = server_fd;
    epoll_ctl(epfd, EPOLL_CTL_ADD, server_fd, &ev);

    while (1) {
        int nfds = epoll_wait(epfd, events, MAX_EVENTS, -1);
        for (int i = 0; i < nfds; i++) {
            if (events[i].data.fd == server_fd) {
                // Accept new client
                client_fd = accept(server_fd, (struct sockaddr*)&address, &addrlen);
                if (client_fd < 0) { perror("accept"); continue; }
                ev.events = EPOLLIN;
                ev.data.fd = client_fd;
                epoll_ctl(epfd, EPOLL_CTL_ADD, client_fd, &ev);
                printf("Client connected.\n");
            } else {
                // Handle client data
                int n = read(events[i].data.fd, buffer, BUF_SIZE - 1);
                if (n <= 0) {
                    close(events[i].data.fd);
                    epoll_ctl(epfd, EPOLL_CTL_DEL, events[i].data.fd, NULL);
                } else {
                    buffer[n] = '\0';
                    printf("[Server] Received: %s\n", buffer);
                    char response[BUF_SIZE + 32];
                    snprintf(response, sizeof(response), "%s%s", ACK_PREFIX, buffer);
                    send(events[i].data.fd, response, strlen(response), 0);
                }
            }
        }
    }

    close(server_fd);
    return 0;
}

