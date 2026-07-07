#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>   // <-- add this line
#include "protocol.h"


void send_task(int sock, struct task *t) {
    if (write(sock, t, sizeof(*t)) != sizeof(*t)) {
        perror("send_task write");
    }
}

void recv_task(int sock, struct task *t) {
    if (read(sock, t, sizeof(*t)) != sizeof(*t)) {
        perror("recv_task read");
    }
}

void send_result(int sock, struct result *r) {
    // send metadata (without pointer itself)
    if (write(sock, r, sizeof(*r) - sizeof(unsigned char *)) 
        != sizeof(*r) - sizeof(unsigned char *)) {
        perror("send_result write header");
    }

    // send pixel data
    int size = (r->end_row - r->start_row + 1) * r->width;
    if (write(sock, r->data, size) != size) {
        perror("send_result write data");
    }
}

void recv_result(int sock, struct result *r) {
    // receive metadata
    if (read(sock, r, sizeof(*r) - sizeof(unsigned char *)) 
        != sizeof(*r) - sizeof(unsigned char *)) {
        perror("recv_result read header");
    }

    // allocate buffer and receive pixel data
    int size = (r->end_row - r->start_row + 1) * r->width;
    r->data = malloc(size);
    if (!r->data) {
        perror("malloc");
        return;
    }
    if (read(sock, r->data, size) != size) {
        perror("recv_result read data");
    }
}

