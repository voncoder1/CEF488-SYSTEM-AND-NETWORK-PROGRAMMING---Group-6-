#include <stdio.h>
#include <time.h>
#include "logger.h"

// Helper: print timestamp
static void print_timestamp() {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    char buf[64];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", t);
    printf("[%s] ", buf);
}

void log_request(const char *method, const char *url) {
    print_timestamp();
    printf("REQUEST: %s %s\n", method, url);
}

void log_cache_hit(const char *url) {
    print_timestamp();
    printf("CACHE HIT: %s\n", url);
}

void log_cache_miss(const char *url) {
    print_timestamp();
    printf("CACHE MISS: %s\n", url);
}

void log_blocked(const char *url) {
    print_timestamp();
    printf("BLOCKED: %s\n", url);
}
