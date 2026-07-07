#ifndef PROTOCOL_H
#define PROTOCOL_H

// Task packet sent from master to worker
struct task {
    int start_row;
    int end_row;
    int width;
    int height;
    double center_x;
    double center_y;
    double zoom;
    int max_iter;
};

// Result packet sent from worker to master
struct result {
    int start_row;
    int end_row;
    int width;              // <-- added so protocol.c can compute buffer size
    unsigned char *data;
};

// Function prototypes
void send_task(int sock, struct task *t);
void recv_task(int sock, struct task *t);

void send_result(int sock, struct result *r);
void recv_result(int sock, struct result *r);

#endif

