CC = gcc
CFLAGS = -Wall -Wextra -g

all: Server Client

Server: TCP_Server.c
	$(CC) $(CFLAGS) -o Server TCP_Server.c

Client: TCP_Client.c
	$(CC) $(CFLAGS) -o Client TCP_Client.c

clean:
	rm -f Server Client

.PHONY: all clean