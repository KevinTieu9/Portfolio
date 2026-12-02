/*
 * process.h
 * CS 375 — lockbox
 *
 * Author: Kevin Tieu
 *
 * Child processes, a pipe, and SIGINT.
 */

#ifndef PROCESS_H
#define PROCESS_H
void install_interrupt_handler(void);
int command_status(void);
int command_hash(const char *stored_name);

#endif
