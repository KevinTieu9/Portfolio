/*
 * client.c
 * CS 375 — lockbox
 *
 * Author: Kevin Tieu
 *
 * Socket client. LIST prints names. GET prints one stored file.
 */

#define _POSIX_C_SOURCE 200809L

#include "lockbox.h"

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>

/*
 * main
 * Connect to the local server and send one request.
 *
 * argument_count - how many words are on the command line
 * argument_list  - those words. argument_list[0] is the program name
 * return 0 if it worked, 1 if it failed
 */
int main(int argument_count, char *argument_list[])
{
    int socket_descriptor;
    struct sockaddr_in address;
    char request[NAME_BUFFER_SIZE + 16];
    char buffer[COPY_BUFFER_SIZE];
    ssize_t bytes_read;

    if (argument_count == 2 && strcmp(argument_list[1], "LIST") == 0) {
        snprintf(request, sizeof(request), "LIST\n");
    } else if (argument_count == 3 && strcmp(argument_list[1], "GET") == 0) {
        snprintf(request, sizeof(request), "GET %s\n", argument_list[2]);
    } else {
        fprintf(stderr, "usage: %s LIST\n  %s GET <name>\n", argument_list[0], argument_list[0]);
        return 1;
    }

    socket_descriptor = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_descriptor < 0) {
        perror("socket");
        return 1;
    }
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_port = htons(SERVE_PORT);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (connect(socket_descriptor, (struct sockaddr *)&address,
                sizeof(address)) == -1) {
        perror("connect");
        close(socket_descriptor);
        return 1;
    }
    write(socket_descriptor, request, strlen(request));
    bytes_read = read(socket_descriptor, buffer, sizeof(buffer));
    while (bytes_read > 0) {
        fwrite(buffer, 1, (size_t)bytes_read, stdout);
        bytes_read = read(socket_descriptor, buffer, sizeof(buffer));
    }
    close(socket_descriptor);
    return 0;
}
