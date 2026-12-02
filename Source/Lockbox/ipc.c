/*
 * ipc.c
 * CS 375 — lockbox
 *
 * Author: Kevin Tieu
 *
 * Map vault/stats.map and protect the counters.
 */

#define _POSIX_C_SOURCE 200809L

#include "ipc.h"
#include "lockbox.h"
#include "vault.h"

#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <semaphore.h>

struct vault_stats {
    sem_t lock;
    int ready;
    int put_count;
    int get_count;
    int list_count;
};

static struct vault_stats *map_stats(int *descriptor_out)
{
    int file_descriptor;
    char stats_path[PATH_BUFFER_SIZE];
    struct vault_stats *stats;
    struct stat file_info;
    int created;

    if (make_stats_path(stats_path, sizeof(stats_path)) != 0) {
        return NULL;
    }
    created = 0;
    file_descriptor = open(stats_path, O_RDWR | O_CREAT, 0600);
    if (file_descriptor < 0) {
        perror(stats_path);
        return NULL;
    }
    if (fstat(file_descriptor, &file_info) == -1) {
        close(file_descriptor);
        return NULL;
    }
    if (file_info.st_size < (off_t)sizeof(struct vault_stats)) {
        ftruncate(file_descriptor, (off_t)sizeof(struct vault_stats));
        created = 1;
    }
    stats = mmap(NULL, sizeof(struct vault_stats),
                 PROT_READ | PROT_WRITE, MAP_SHARED, file_descriptor, 0);
    if (stats == MAP_FAILED) {
        close(file_descriptor);
        return NULL;
    }
    if (created || stats->ready != 1) {
        memset(stats, 0, sizeof(*stats));
        sem_init(&stats->lock, 1, 1);
        stats->ready = 1;
    }
    *descriptor_out = file_descriptor;
    return stats;
}

static int bump_counter(int counter_kind)
{
    struct vault_stats *stats;
    int file_descriptor;

    stats = map_stats(&file_descriptor);
    if (stats == NULL) {
        return 1;
    }
    sem_wait(&stats->lock);
    if (counter_kind == 0) {
        stats->put_count = stats->put_count + 1;
    } else if (counter_kind == 1) {
        stats->get_count = stats->get_count + 1;
    } else {
        stats->list_count = stats->list_count + 1;
    }
    sem_post(&stats->lock);
    munmap(stats, sizeof(struct vault_stats));
    close(file_descriptor);
    return 0;
}

int stats_add_put(void) { return bump_counter(0); }
int stats_add_get(void) { return bump_counter(1); }
int stats_add_list(void) { return bump_counter(2); }

/*
 * command_stats
 * Print the shared put, get, and list counts.
 *
 * return 0 if it worked, 1 if the map failed
 */
int command_stats(void)
{
    struct vault_stats *stats;
    int file_descriptor;

    stats = map_stats(&file_descriptor);
    if (stats == NULL) {
        return 1;
    }
    sem_wait(&stats->lock);
    printf("shared puts:  %d\n", stats->put_count);
    printf("shared gets:  %d\n", stats->get_count);
    printf("shared lists: %d\n", stats->list_count);
    sem_post(&stats->lock);
    munmap(stats, sizeof(struct vault_stats));
    close(file_descriptor);
    return 0;
}
