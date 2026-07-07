CC = gcc
CFLAGS = -Wall -Wextra -O2

OBJS = mandelbrot.o protocol.o

all: master worker test

master: master.o $(OBJS)
	$(CC) $(CFLAGS) -o master master.o $(OBJS)

worker: worker.o $(OBJS)
	 	$(CC) $(CFLAGS) -o worker worker.o $(OBJS)

test: test.o mandelbrot.o
		   	$(CC) $(CFLAGS) -o test test.o mandelbrot.o

mandelbrot.o: mandelbrot.c mandelbrot.h
	   			$(CC) $(CFLAGS) -c mandelbrot.c

protocol.o: protocol.c protocol.h
	  				 	$(CC) $(CFLAGS) -c protocol.c

master.o: master.c protocol.h mandelbrot.h
	  						$(CC) $(CFLAGS) -c master.c

worker.o: worker.c protocol.h mandelbrot.h
	      							 	$(CC) $(CFLAGS) -c worker.c

test.o: test.c mandelbrot.h
	    																												$(CC) $(CFLAGS) -c test.c		

clean:
						    rm -f *.o master worker test

test_local: test_local.o mandelbrot.o
	    $(CC) -o test_local test_local.o mandelbrot.o
