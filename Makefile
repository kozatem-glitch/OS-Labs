CC = gcc
CFLAGS = -O2 -Wall -Wextra -pthread

all: server client

server: server.c common.h
	$(CC) $(CFLAGS) server.c -o server

client: client.c common.h
	$(CC) $(CFLAGS) client.c -o client

clean:
	rm -f server client

distclean: clean
	rm -f chat_shm.file *.log

.PHONY: all clean distclean
