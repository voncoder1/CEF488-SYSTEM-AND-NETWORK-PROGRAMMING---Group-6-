#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>

#include "protocol.h"
#include "mandelbrot.h"

int main(int argc, char *argv[]) {
    if (argc != 8) {
        fprintf(stderr, "Usage: %s <port> <width> <height> <max_iter> <center_x> <center_y> <zoom>\n", argv[0]);
        return 1;
    }

    int port      = atoi(argv[1]);
    int width     = atoi(argv[2]);
    int height    = atoi(argv[3]);
    int max_iter  = atoi(argv[4]);
    double center_x = atof(argv[5]);
    double center_y = atof(argv[6]);
    double zoom     = atof(argv[7]);

    // Allocate image buffer
    unsigned char *pixels = malloc(width * height);
    if (!pixels) {
        perror("malloc");
        return 1;
    }

    // Create listening socket
    int listen_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_sock < 0) {
        perror("socket");
        free(pixels);
        return 1;
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);

    if (bind(listen_sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind");
        close(listen_sock);
        free(pixels);
        return 1;
    }

    if (listen(listen_sock, 4) < 0) {
        perror("listen");
        close(listen_sock);
        free(pixels);
        return 1;
    }

    printf("Master listening on port %d...\n", port);

    int next_row = 0;
    while (next_row < height) {
        // Accept a worker
        int worker_sock = accept(listen_sock, NULL, NULL);
        if (worker_sock < 0) {
            perror("accept");
            break;
        }
        printf("Worker connected.\n");

        // Prepare a task (send 10 rows at a time)
        struct task t;
        t.start_row = next_row;
        t.end_row   = next_row + 9;
        if (t.end_row >= height) t.end_row = height - 1;
        t.width     = width;
        t.height    = height;
        t.center_x  = center_x;
        t.center_y  = center_y;
        t.zoom      = zoom;
        t.max_iter  = max_iter;

        send_task(worker_sock, &t);

        // Receive result
        struct result r;
        recv_result(worker_sock, &r);

        // Copy result data into pixels buffer
        int rows = r.end_row - r.start_row + 1;
        memcpy(pixels + r.start_row * width, r.data, rows * width);
        free(r.data);

        close(worker_sock);

        next_row = t.end_row + 1;
    }

    // Write final image
    write_ppm("mandelbrot.ppm", pixels, width, height);
    printf("Final image written to mandelbrot.ppm\n");

    free(pixels);
    close(listen_sock);
    return 0;
}

