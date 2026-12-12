CC = gcc
CFLAGS = -Wall -Wextra
LDFLAGS = -lrt

all: parent child1 child2

parent: parent.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

child1: child1.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

child2: child2.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

clean:
	rm -f parent child1 child2

.PHONY: all clean