#ifndef CACHE_H
#define CACHE_H

// Cache entry structure
typedef struct CacheEntry {
    char *url;              // key
    char *response;         // value
    time_t timestamp;       // when stored
    struct CacheEntry *prev, *next;
} CacheEntry;

// Functions
void cache_init(size_t max_entries, int ttl_seconds);
char* cache_lookup(const char *url);
void cache_store(const char *url, const char *response);
void cache_cleanup();

#endif
