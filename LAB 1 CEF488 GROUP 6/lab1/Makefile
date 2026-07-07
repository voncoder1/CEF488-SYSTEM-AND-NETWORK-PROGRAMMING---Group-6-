# Advanced Makefile for Lab 1 Daemon

CC = gcc
CFLAGS = -Wall -Wextra -Werror
TARGET = lab1_daemon
SRC = lab1_daemon.c
PIDFILE = /tmp/mydaemon.pid
LOGFILE = /tmp/mydaemon.log

all: $(TARGET)

$(TARGET): $(SRC)
	    $(CC) $(CFLAGS) $(SRC) -o $(TARGET)

run: $(TARGET)
	    ./$(TARGET) &
	    @echo "Daemon started. PID stored in $(PIDFILE)."

stop:
	   	 @if [ -f $(PIDFILE) ]; then \
       		 kill -TERM `cat $(PIDFILE)`; \
	       	 echo "Daemon stopped."; \
   		 else \
       		 echo "No PID file found. Daemon may not be running."; \
   		 fi

log:
	   	 @echo "Showing daemon logs from $(LOGFILE):"
	   		 @tail -f $(LOGFILE)

clean:
	   		 rm -f $(TARGET)
	   			 @if [ -f $(PIDFILE) ]; then rm -f $(PIDFILE); fi
	   					 @if [ -f $(LOGFILE) ]; then rm -f $(LOGFILE); fi
	
