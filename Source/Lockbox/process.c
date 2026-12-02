/*
 * process.c
 * CS 375 — lockbox
 *
 * Author: Kevin Tieu
 *
 * status uses fork. hash uses a pipe. SIGINT stops a blocked wait.
 */

#include "process.h"
#include "lockbox.h"
#include "vault.h"
#include "env.h"
#include "log.h"

#include <stdio.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/wait.h>
#include <fcntl.h>

static void handle_interrupt(int signal_number)
{
    (void)signal_number;
}

/*
 * install_interrupt_handler
 * Catch SIGINT so a blocked read or accept can return.
 */
void install_interrupt_handler(void)
{
    signal(SIGINT, handle_interrupt);
}

static int print_status_report(void)
{
    DIR *vault_folder;
    struct dirent *entry;
    int file_count;

    vault_folder = opendir(vault_directory());
    if (vault_folder == NULL) {
        perror(vault_directory());
        return 1;
    }
    file_count = 0;
    entry = readdir(vault_folder);
    while (entry != NULL) {
        if (!is_bookkeeping_name(entry->d_name)) {
            file_count = file_count + 1;
        }
        entry = readdir(vault_folder);
    }
    closedir(vault_folder);
    printf("vault: %s\n", vault_directory());
    printf("stored files: %d\n", file_count);
    fflush(stdout);
    return 0;
}

/*
 * command_status
 * Fork. The child prints the report. The parent waits.
 *
 * return 0 if it worked, 1 if fork or wait failed
 */
int command_status(void)
{
    pid_t child_process_id;
    int wait_status;

    child_process_id = fork();
    if (child_process_id < 0) {
        perror("fork");
        return 1;
    }
    if (child_process_id == 0) {
        _exit(print_status_report());
    }
    if (waitpid(child_process_id, &wait_status, 0) == -1) {
        perror("waitpid");
        return 1;
    }
    log_action("STATUS");
    return 0;
}

static int byte_sum_for_file(const char *vault_path, unsigned long *sum_out)
{
    int input_descriptor;
    unsigned char buffer[COPY_BUFFER_SIZE];
    ssize_t bytes_read;
    ssize_t index;
    unsigned long sum;

    input_descriptor = open(vault_path, O_RDONLY);
    if (input_descriptor < 0) {
        perror(vault_path);
        return 1;
    }
    sum = 0;
    bytes_read = read(input_descriptor, buffer, sizeof(buffer));
    while (bytes_read > 0) {
        index = 0;
        while (index < bytes_read) {
            sum = sum + buffer[index];
            index = index + 1;
        }
        bytes_read = read(input_descriptor, buffer, sizeof(buffer));
    }
    close(input_descriptor);
    if (bytes_read < 0) {
        return 1;
    }
    *sum_out = sum;
    return 0;
}

/*
 * command_hash
 * Parent and child share a pipe. The child writes SUM <number>.
 * The parent prints that line.
 *
 * stored_name - name inside the vault
 * return 0 if it worked, 1 if it failed
 */
int command_hash(const char *stored_name)
{
    int pipe_descriptors[2];
    pid_t child_process_id;
    char vault_path[PATH_BUFFER_SIZE];
    char reply[64];
    ssize_t bytes_read;
    unsigned long sum;
    int wait_status;

    if (make_vault_path(vault_path, sizeof(vault_path), stored_name) != 0) {
        return 1;
    }
    if (pipe(pipe_descriptors) == -1) {
        perror("pipe");
        return 1;
    }
    child_process_id = fork();
    if (child_process_id < 0) {
        perror("fork");
        return 1;
    }
    if (child_process_id == 0) {
        close(pipe_descriptors[0]);
        if (byte_sum_for_file(vault_path, &sum) != 0) {
            _exit(1);
        }
        snprintf(reply, sizeof(reply), "SUM %lu\n", sum);
        write(pipe_descriptors[1], reply, strlen(reply));
        close(pipe_descriptors[1]);
        _exit(0);
    }
    close(pipe_descriptors[1]);
    bytes_read = read(pipe_descriptors[0], reply, sizeof(reply) - 1);
    close(pipe_descriptors[0]);
    waitpid(child_process_id, &wait_status, 0);
    if (bytes_read > 0) {
        reply[bytes_read] = '\0';
        fputs(reply, stdout);
    }
    log_action("HASH");
    return 0;
}
