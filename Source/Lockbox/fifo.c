/*
 * fifo.c
 * CS 375 — lockbox
 *
 * Author: Kevin Tieu
 *
 * Read LIST from the named pipe and print stored names.
 */

#define _POSIX_C_SOURCE 200809L

#include "fifo.h"
#include "lockbox.h"
#include "vault.h"
#include "commands.h"
#include "log.h"

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>

/*
 * command_fifo
 * Create the pipe and read LIST lines until SIGINT.
 *
 * return 0 after a signal, 1 if setup failed
 */
int command_fifo(void)
{
    char fifo_path[PATH_BUFFER_SIZE];
    int fifo_descriptor;
    FILE *fifo_stream;
    char line[LINE_BUFFER_SIZE];

    if (make_fifo_path(fifo_path, sizeof(fifo_path)) != 0) {
        return 1;
    }
    if (mkfifo(fifo_path, 0600) == -1 && errno != EEXIST) {
        perror(fifo_path);
        return 1;
    }
    printf("fifo on %s (echo LIST > that path)\n", fifo_path);
    while (1) {
        fifo_descriptor = open(fifo_path, O_RDONLY);
        if (fifo_descriptor < 0) {
            if (errno == EINTR) {
                break;
            }
            perror(fifo_path);
            return 1;
        }
        fifo_stream = fdopen(fifo_descriptor, "r");
        if (fifo_stream == NULL) {
            close(fifo_descriptor);
            return 1;
        }
        while (fgets(line, (int)sizeof(line), fifo_stream) != NULL) {
            if (line[0] != '\0' && line[strlen(line) - 1] == '\n') {
                line[strlen(line) - 1] = '\0';
            }
            if (strcmp(line, "LIST") == 0) {
                command_list();
            }
        }
        fclose(fifo_stream);
    }
    log_action("FIFO STOP");
    return 0;
}
