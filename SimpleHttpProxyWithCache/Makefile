# Simple HTTP Proxy Project Makefile

CC = gcc
CFLAGS = -Wall -Wextra -pthread

# Targets
all: proxy client

proxy: proxy.c cache.c logger.c filter.c
	    $(CC) $(CFLAGS) -o proxy proxy.c cache.c logger.c filter.c

client: client.c
	   		 $(CC) $(CFLAGS) -o client client.c

clean:
	   					 rm -f proxy client *.o client_*.log
