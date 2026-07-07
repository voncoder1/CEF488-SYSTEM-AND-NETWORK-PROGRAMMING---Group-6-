#ifndef LOGGER_H
#define LOGGER_H

void log_request(const char *method, const char *url);
void log_cache_hit(const char *url);
void log_cache_miss(const char *url);
void log_blocked(const char *url);

#endif
