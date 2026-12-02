/*
 * ipc.h
 * CS 375 — lockbox
 *
 * Author: Kevin Tieu
 *
 * Shared memory counters and a process-shared semaphore.
 */

#ifndef IPC_H
#define IPC_H
int stats_add_put(void);
int stats_add_get(void);
int stats_add_list(void);
int command_stats(void);

#endif
