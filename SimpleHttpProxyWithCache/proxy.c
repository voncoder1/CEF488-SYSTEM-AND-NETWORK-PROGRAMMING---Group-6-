#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <pthread.h>

#include "cache.h"
#include "logger.h"
#include "filter.h"

#define PORT 8080
#define MAX_CLIENTS 100
#define BUFFER_SIZE 8192

void *handle_client(void *arg) {
    int client_sock = *(int *)arg;
    free(arg);

    char buffer[BUFFER_SIZE];
    int bytes_read = recv(client_sock, buffer, sizeof(buffer)-1, 0);
    if (bytes_read <= 0) {
        close(client_sock);
        pthread_exit(NULL);
    }
    buffer[bytes_read] = '\0';

    char method[16], url[1024], protocol[16];
    sscanf(buffer, "%s %s %s", method, url, protocol);

    log_request(method, url);

    // Filtering

    if (is_blacklisted(url)) {
        log_blocked(url);
        const char *msg = "HTTP/1.1 403 Forbidden\r\n\r\nBlocked by proxy\n";
        send(client_sock, msg, strlen(msg), 0);
        close(client_sock);
        pthread_exit(NULL);
    }

    if (!is_whitelisted(url)) {
        log_blocked(url);
        const char *msg = "HTTP/1.1 403 Forbidden\r\n\r\nDomain not whitelisted\n";
        send(client_sock, msg, strlen(msg), 0);
        close(client_sock);
        pthread_exit(NULL);
    }

    // Cache lookup
    char *cached_response = cache_lookup(url);
    if (cached_response) {
        send(client_sock, cached_response, strlen(cached_response), 0);
        log_cache_hit(url);
    } else {
        // Forward to origin
        char host[256], path[1024];
        int origin_port = 80;
        sscanf(url, "http://%255[^/]%1023s", host, path);

        struct hostent *server = gethostbyname(host);
        if (!server) {
            perror("gethostbyname");
            close(client_sock);
            pthread_exit(NULL);
        }

        int origin_sock = socket(AF_INET, SOCK_STREAM, 0);
        struct sockaddr_in origin_addr;
        memset(&origin_addr, 0, sizeof(origin_addr));
        origin_addr.sin_family = AF_INET;
        origin_addr.sin_port = htons(origin_port);
        memcpy(&origin_addr.sin_addr.s_addr, server->h_addr, server->h_length);

        if (connect(origin_sock, (struct sockaddr *)&origin_addr, sizeof(origin_addr)) < 0) {
            perror("connect to origin");
            close(client_sock);
            pthread_exit(NULL);
        }

        send(origin_sock, buffer, bytes_read, 0);

        char response[BUFFER_SIZE];
        int resp_len = recv(origin_sock, response, sizeof(response)-1, 0);
        if (resp_len > 0) {
            response[resp_len] = '\0';
            send(client_sock, response, resp_len, 0);

            cache_store(url, response);
            log_cache_miss(url);
        }

        close(origin_sock);
    }

    close(client_sock);
    pthread_exit(NULL);
}

int main() {
    cache_init(100, 300);   // 100 entries, 5 min TTL
    filter_init();

    int server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock < 0) { perror("socket"); exit(1); }

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(server_sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind");
        exit(1);
    }

    listen(server_sock, MAX_CLIENTS);
    printf("Proxy listening on port %d...\n", PORT);

    while (1) {
        int client_sock = accept(server_sock, NULL, NULL);
        if (client_sock < 0) { perror("accept"); continue; }

        int *pclient = malloc(sizeof(int));
        *pclient = client_sock;
        pthread_t tid;
        pthread_create(&tid, NULL, handle_client, pclient);
        pthread_detach(tid);
    }

    close(server_sock);
    cache_cleanup();
    return 0;
}

