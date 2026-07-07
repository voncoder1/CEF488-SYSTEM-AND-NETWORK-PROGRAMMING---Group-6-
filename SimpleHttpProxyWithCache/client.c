#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define BUFFER_SIZE 8192

int main(int argc, char *argv[]) {
    if (argc < 4) {
        fprintf(stderr, "Usage: %s <proxy_ip> <proxy_port> <url>\n", argv[0]);
        exit(1);
    }

    char *proxy_ip = argv[1];
    int proxy_port = atoi(argv[2]);
    char *url = argv[3];

    // Create socket
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) { perror("socket"); exit(1); }

    struct sockaddr_in proxy_addr;
    memset(&proxy_addr, 0, sizeof(proxy_addr));
    proxy_addr.sin_family = AF_INET;
    proxy_addr.sin_port = htons(proxy_port);
    inet_pton(AF_INET, proxy_ip, &proxy_addr.sin_addr);

    if (connect(sock, (struct sockaddr *)&proxy_addr, sizeof(proxy_addr)) < 0) {
        perror("connect");
        exit(1);
    }

    // Build HTTP request
    char request[BUFFER_SIZE];
    snprintf(request, sizeof(request),
             "GET %s HTTP/1.0\r\n"
             "Host: %s\r\n"
             "Connection: close\r\n\r\n",
             url, url);

    // Send request to proxy
    send(sock, request, strlen(request), 0);

    // Receive response
    char response[BUFFER_SIZE];
    int bytes;
    while ((bytes = recv(sock, response, sizeof(response)-1, 0)) > 0) {
        response[bytes] = '\0';
        printf("%s", response);
    }

    close(sock);
    return 0;
}
