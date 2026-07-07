#ifndef FILTER_H
#define FILTER_H

// Initialize filter lists
void filter_init();

// Check if URL is blacklisted
int is_blacklisted(const char *url);

// Check if URL is whitelisted
int is_whitelisted(const char *url);

// Add/remove domains dynamically (optional)
void add_blacklist(const char *domain);
void add_whitelist(const char *domain);

#endif
