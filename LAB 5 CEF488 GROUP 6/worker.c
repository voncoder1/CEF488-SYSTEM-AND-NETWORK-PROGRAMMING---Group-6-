#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#include "protocol.h"
#include "mandelbrot.h"

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <master_ip> <port>\n", argv[0]);
        return 1;
    }

    const char *master_ip = argv[1];
    int port = atoi(argv[2]);

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) { perror("socket"); return 1; }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);

    if (inet_pton(AF_INET, master_ip, &addr.sin_addr) <= 0) {
        perror("inet_pton");
        close(sock);
        return 1;
    }

    if (connect(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("connect");
        close(sock);
        return 1;
    }

    printf("Connected to master at %s:%d\n", master_ip, port);

    // Receive task
    struct task t;
    recv_task(sock, &t);

    int rows = t.end_row - t.start_row + 1;
    unsigned char *buffer = malloc(rows * t.width);
    if (!buffer) { perror("malloc"); close(sock); return 1; }

    // Compute rows correctly
    for (int row = t.start_row; row <= t.end_row; row++) {
        compute_row(row,                          // int row index
                    buffer + (row - t.start_row) * t.width, // pointer to row start
                    t.width, t.height,
                    t.center_x, t.center_y,
                    t.zoom, t.max_iter);
    }

    // Prepare result
    struct result r;
    r.start_row = t.start_row;
    r.end_row   = t.end_row;
    r.width     = t.width;
    r.data      = buffer;

    send_result(sock, &r);

    free(buffer);
    close(sock);
    printf("Result sent for rows %d–%d\n", r.start_row, r.end_row);

    return 0;
}

