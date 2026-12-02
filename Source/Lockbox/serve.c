/*
 * serve.c
 * CS 375 — lockbox
 *
 * Author: Kevin Tieu
 *
 * Listen on 127.0.0.1 only. Clients send LIST or GET name.
 */

#define _POSIX_C_SOURCE 200809L

#include "serve.h"
#include "lockbox.h"
#include "vault.h"
#include "env.h"
#include "log.h"
#include "copy.h"

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <pthread.h>
#include <stdint.h>

static int write_all(int output_descriptor, const char *data, size_t length)
{
    size_t sent;
    ssize_t bytes_written;

    sent = 0;
    while (sent < length) {
        bytes_written = write(output_descriptor, data + sent, length - sent);
        if (bytes_written < 0) {
            return 1;
        }
        sent = sent + (size_t)bytes_written;
    }
    return 0;
}

static void handle_list(int client_descriptor)
{
    DIR *vault_folder;
    struct dirent *entry;
    char line[NAME_BUFFER_SIZE + 32];

    vault_folder = opendir(vault_directory());
    if (vault_folder == NULL) {
        write_all(client_descriptor, "ERR\n", 4);
        return;
    }
    entry = readdir(vault_folder);
    while (entry != NULL) {
        if (!is_bookkeeping_name(entry->d_name)) {
            snprintf(line, sizeof(line), "%s\n", entry->d_name);
            write_all(client_descriptor, line, strlen(line));
        }
        entry = readdir(vault_folder);
    }
    closedir(vault_folder);
}

static void handle_get(int client_descriptor, const char *stored_name)
{
    int input_descriptor;
    char vault_path[PATH_BUFFER_SIZE];

    if (make_vault_path(vault_path, sizeof(vault_path), stored_name) != 0) {
        write_all(client_descriptor, "ERR bad name\n", 14);
        return;
    }
    input_descriptor = open(vault_path, O_RDONLY);
    if (input_descriptor < 0) {
        write_all(client_descriptor, "ERR missing\n", 13);
        return;
    }
    copy_descriptor(input_descriptor, client_descriptor);
    close(input_descriptor);
}

static void handle_client(int client_descriptor)
{
    FILE *client_stream;
    char line[NAME_BUFFER_SIZE + 16];
    size_t length;

    client_stream = fdopen(client_descriptor, "r+");
    if (client_stream == NULL) {
        close(client_descriptor);
        return;
    }
    if (fgets(line, (int)sizeof(line), client_stream) == NULL) {
        fclose(client_stream);
        return;
    }
    length = strlen(line);
    if (length > 0 && line[length - 1] == '\n') {
        line[length - 1] = '\0';
    }
    if (strcmp(line, "LIST") == 0) {
        handle_list(client_descriptor);
    } else if (strncmp(line, "GET ", 4) == 0) {
        handle_get(client_descriptor, line + 4);
    } else {
        write_all(client_descriptor, "ERR use LIST\n", 14);
    }
    fclose(client_stream);
}

static void *client_thread(void *thread_argument)
{
    handle_client((int)(intptr_t)thread_argument);
    return NULL;
}

/*
 * command_serve
 * Listen on 127.0.0.1. Stop on SIGINT.
 *
 * return 1 if setup failed, 0 after the loop ends
 */
int command_serve(void)
{
    int listen_descriptor;
    int client_descriptor;
    int reuse;
    struct sockaddr_in address;
    socklen_t address_size;

    listen_descriptor = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_descriptor < 0) {
        perror("socket");
        return 1;
    }
    reuse = 1;
    setsockopt(listen_descriptor, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_port = htons(SERVE_PORT);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(listen_descriptor, (struct sockaddr *)&address, sizeof(address)) == -1) {
        perror("bind");
        close(listen_descriptor);
        return 1;
    }
    if (listen(listen_descriptor, SERVE_BACKLOG) == -1) {
        perror("listen");
        close(listen_descriptor);
        return 1;
    }
    printf("serve on 127.0.0.1:%d\n", SERVE_PORT);
    while (1) {
        address_size = sizeof(address);
        client_descriptor = accept(listen_descriptor,
                                   (struct sockaddr *)&address, &address_size);
        if (client_descriptor < 0) {
            if (errno == EINTR) {
                break;
            }
            continue;
        }
        pthread_t thread_id;
        if (pthread_create(&thread_id, NULL, client_thread,
                           (void *)(intptr_t)client_descriptor) == 0) {
            pthread_detach(thread_id);
        } else {
            close(client_descriptor);
        }
    }
    close(listen_descriptor);
    return 0;
}
