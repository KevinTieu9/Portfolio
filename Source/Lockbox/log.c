/*
 * log.c
 * CS 375 — lockbox
 *
 * Author: Kevin Tieu
 *
 * Open the log with fopen and append one line.
 */

#include "log.h"
#include "lockbox.h"
#include "vault.h"

#include <stdio.h>
#include <time.h>

/*
 * log_action
 * Append one line to vault/lockbox.log.
 * "a" keeps old lines. A failed log write does not undo the command.
 *
 * message - text to store
 */
void log_action(const char *message)
{
    FILE *log_file;
    char log_path[PATH_BUFFER_SIZE];
    char time_text[32];
    time_t now;
    struct tm *local_time;

    if (make_log_path(log_path, sizeof(log_path)) != 0) {
        return;
    }
    log_file = fopen(log_path, "a");
    if (log_file == NULL) {
        perror(log_path);
        return;
    }
    now = time(NULL);
    local_time = localtime(&now);
    if (local_time == NULL) {
        fprintf(log_file, "%s\n", message);
    } else {
        strftime(time_text, sizeof(time_text), "%Y-%m-%d %H:%M:%S", local_time);
        fprintf(log_file, "%s %s\n", time_text, message);
    }
    fclose(log_file);
}
