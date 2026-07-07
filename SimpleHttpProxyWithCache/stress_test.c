// stress_test.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>

#define PORT 8080
#define SERVER_IP "127.0.0.1"   // Change to your proxy server IP
#define NUM_CLIENTS 10
#define BUF_SIZE 1024

void* client_thread(void* arg) {
    int sock;
    struct sockaddr_in server_addr;
    char buffer[BUF_SIZE];
    char *request = "GET http://example.com HTTP/1.0\r\nHost: example.com\r\n\r\n";

    // Create socket
    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("Socket creation failed");
        pthread_exit(NULL);
    }

    // Configure server address
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = inet_addr(SERVER_IP);

    // Connect to proxy
    if (connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Connection failed");
        close(sock);
        pthread_exit(NULL);
    }

    // Send request
    send(sock, request, strlen(request), 0);

    // Receive response
    int n = read(sock, buffer, BUF_SIZE - 1);
    if (n > 0) {
        buffer[n] = '\0';
        printf("Client %ld received:\n%s\n", (long)arg, buffer);
    }

    close(sock);
    pthread_exit(NULL);
}

int main() {
    pthread_t threads[NUM_CLIENTS];

    // Launch multiple clients concurrently
    for (long i = 0; i < NUM_CLIENTS; i++) {
        pthread_create(&threads[i], NULL, client_thread, (void*)i);
    }

    // Wait for all clients to finish
    for (int i = 0; i < NUM_CLIENTS; i++) {
        pthread_join(threads[i], NULL);
    }

    printf("Stress test completed with %d clients.\n", NUM_CLIENTS);
    return 0;
}
