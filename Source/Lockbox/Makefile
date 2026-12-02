# lockbox
CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -g
BIN = lockbox

CLIENT = lockbox_client

all: $(BIN) $(CLIENT)

$(CLIENT): client.c lockbox.h
	$(CC) $(CFLAGS) -o $(CLIENT) client.c

$(BIN): main.c env.c vault.c log.c copy.c commands.c screen.c index.c process.c ipc.c fifo.c serve.c
	$(CC) $(CFLAGS) -o $(BIN) main.c env.c vault.c log.c copy.c commands.c screen.c index.c process.c ipc.c fifo.c serve.c -lncurses -pthread

clean:
	rm -f $(BIN)
	rm -f $(CLIENT)
