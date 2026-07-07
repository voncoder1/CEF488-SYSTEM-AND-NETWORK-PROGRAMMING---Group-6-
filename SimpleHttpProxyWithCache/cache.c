#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "cache.h"

static CacheEntry *head = NULL, *tail = NULL;
static size_t current_entries = 0;
static size_t max_entries = 50;   // default size
static int ttl = 300;             // default 5 minutes

// Initialize cache
void cache_init(size_t max_e, int ttl_seconds) {
    max_entries = max_e;
    ttl = ttl_seconds;
}

// Move entry to front (LRU)
static void move_to_front(CacheEntry *entry) {
    if (entry == head) return;

    // detach
    if (entry->prev) entry->prev->next = entry->next;
    if (entry->next) entry->next->prev = entry->prev;
    if (entry == tail) tail = entry->prev;

    // insert at head
    entry->prev = NULL;
    entry->next = head;
    if (head) head->prev = entry;
    head = entry;
    if (!tail) tail = entry;
}

// Evict least recently used
static void evict_lru() {
    if (!tail) return;
    CacheEntry *victim = tail;
    if (victim->prev) victim->prev->next = NULL;
    tail = victim->prev;
    if (!tail) head = NULL;

    free(victim->url);
    free(victim->response);
    free(victim);
    current_entries--;
}

// Lookup
char* cache_lookup(const char *url) {
    CacheEntry *cur = head;
    while (cur) {
        if (strcmp(cur->url, url) == 0) {
            // check expiration
            time_t now = time(NULL);
            if (difftime(now, cur->timestamp) > ttl) {
                // expired
                return NULL;
            }
            move_to_front(cur);
            return cur->response;
        }
        cur = cur->next;
    }
    return NULL;
}

// Store
void cache_store(const char *url, const char *response) {
    // if exists, update
    CacheEntry *cur = head;
    while (cur) {
        if (strcmp(cur->url, url) == 0) {
            free(cur->response);
            cur->response = strdup(response);
            cur->timestamp = time(NULL);
            move_to_front(cur);
            return;
        }
        cur = cur->next;
    }

    // new entry
    CacheEntry *entry = malloc(sizeof(CacheEntry));
    entry->url = strdup(url);
    entry->response = strdup(response);
    entry->timestamp = time(NULL);
    entry->prev = NULL;
    entry->next = head;
    if (head) head->prev = entry;
    head = entry;
    if (!tail) tail = entry;
    current_entries++;

    if (current_entries > max_entries) {
        evict_lru();
    }
}

// Cleanup
void cache_cleanup() {
    CacheEntry *cur = head;
    while (cur) {
        CacheEntry *next = cur->next;
        free(cur->url);
        free(cur->response);
        free(cur);
        cur = next;
    }
    head = tail = NULL;
    current_entries = 0;
}
