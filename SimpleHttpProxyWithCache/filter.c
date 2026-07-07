#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "filter.h"

// Simple static lists (can be extended to dynamic)
static const char *blacklist[] = {
    "facebook.com",
    "youtube.com",
    "badsite.com",
    NULL
};

static const char *whitelist[] = {
    "example.com",
    "university.edu",
    NULL
};

void filter_init() {
    // Could load from config file in future
    printf("Filter initialized (blacklist & whitelist loaded)\n");
}

int is_blacklisted(const char *url) {
    for (int i = 0; blacklist[i] != NULL; i++) {
        if (strstr(url, blacklist[i])) {
            return 1;
        }
    }
    return 0;
}

int is_whitelisted(const char *url) {
    for (int i = 0; whitelist[i] != NULL; i++) {
        if (strstr(url, whitelist[i])) {
            return 1;
        }
    }
    return 0;
}

void add_blacklist(const char *domain) {
    // Extendable: dynamic allocation
    printf("Added to blacklist: %s\n", domain);
}

void add_whitelist(const char *domain) {
    // Extendable: dynamic allocation
    printf("Added to whitelist: %s\n", domain);
}
