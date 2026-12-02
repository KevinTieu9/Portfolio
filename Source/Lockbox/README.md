# Lockbox
**Course:** Personal Project for CS 375 — Fall 2026
**Author:** Kevin Tieu

## Overview

A multi-feature command-line utility. It dispatches commands, copies files, handles environment variables, maintains a binary index, logs activity, controls processes, offers a screen-based menu, and supports shared-memory statistics, named pipes, and a multi-threaded server.

Requires a Linux operating system or WSL to run and will not run natively on Windows.

## What the Program Does

The main program reads command-line options and routes work to modules for copy, environment, index, log, process, terminal, menu, FIFO, shared-memory statistics, and vault operations. A companion client program talks to the server. Data is stored in fixed binary records, plain-text logs, and a memory-mapped statistics file.

## Files

Source files the program may include:

| File | Description |
|------|-------------|
| `main.c`, `lockbox.h` | Entry point and shared definitions |
| `client.c` | Client for the server |
| `commands.c/.h` | Command dispatch |
| `copy.c/.h` | File copy |
| `env.c/.h` | Environment handling |
| `fifo.c/.h` | Named-pipe support |
| `index.c/.h` | Binary index |
| `ipc.c/.h` | Shared-memory counters with process-shared semaphore |
| `log.c/.h` | Activity log |
| `menu.c/.h` | Menu interface |
| `process.c/.h` | Process control |
| `screen.c/.h` | Terminal file list, arrow keys, q to quit |
| `serve.c/.h` | Multi-threaded server |
| `term.c/.h` | Terminal attributes |
| `vault.c/.h` | Vault storage |

## Techniques

- File I/O and binary records
- `getopt` for options
- Process control
- Terminal attributes (`termios`)
- Memory-mapped shared statistics protected by a process-shared semaphore
- Named pipes (FIFOs)
- POSIX threads (one thread per client)
- Sockets

## Build and Run

```bash
sudo apt install build-essential libncurses-dev
make
./lockbox