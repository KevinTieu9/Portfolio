/*
 * player1.c
 * CS 375 Programming Assignment 2 — A Game of Pipes
 *
 * Author: Kevin Tieu
 *
 * Player 1 starts the game.
 * It creates two named pipes, reads an opening board of 5s and 7s,
 * makes the first move, then takes turns with player 2.
 *
 * Strategy for player 1:
 * Find the longest run of the same digit (all 5s or all 7s).
 * If two runs are the same length, use the leftmost one.
 * Shorten that run by exactly one character.
 *
 * gcc -Wall -Wextra -std=c11 -o player1 player1.c
 * Start this program before player 2.
 * ./player1
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>

#define PIPE_PLAYER1_TO_PLAYER2 "pipe_player1_to_player2"
#define PIPE_PLAYER2_TO_PLAYER1 "pipe_player2_to_player1"
#define MAX_BOARD_LENGTH 128
#define WINNER_FLAG '1'
#define PIPE_PERMISSIONS 0666

/*
 * start_string_is_valid
 * Return 1 if start_line is a non-empty string of only 5 and 7.
 * Return 0 if start_line is empty or holds any other character.
 *
 * start_line - the opening line, newline already removed
 */
int start_string_is_valid(const char *start_line)
{
    int index;

    if (start_line == NULL || start_line[0] == '\0') {
        return 0;
    }

    for (index = 0; start_line[index] != '\0'; index++) {
        if (start_line[index] != '5' && start_line[index] != '7') {
            return 0;
        }
    }

    return 1;
}

/*
 * read_opening_board
 * Prompt the user and read one line with fgets.
 * Strip the newline. Reject a line that is too long or that
 * fails start_string_is_valid. Keep asking until the line is usable.
 *
 * current_board - caller array, at least MAX_BOARD_LENGTH + 1 bytes
 * return 0 if current_board now holds a usable board, 1 if input ended
 */
int read_opening_board(char *current_board)
{
    char line[MAX_BOARD_LENGTH + 2];
    size_t length;
    int extra_character;

    printf("Enter a string of 5s and 7s (at most %d characters):\n",
           MAX_BOARD_LENGTH);

    while (1) {
        if (fgets(line, (int)sizeof(line), stdin) == NULL) {
            fprintf(stderr, "No opening board was entered.\n");
            return 1;
        }

        length = strlen(line);
        if (length > 0 && line[length - 1] == '\n') {
            line[length - 1] = '\0';
            length--;
        } else if (length == sizeof(line) - 1) {
            fprintf(stderr, "That string is too long. Try again.\n");
            extra_character = getchar();
            while (extra_character != '\n' && extra_character != EOF) {
                extra_character = getchar();
            }
            continue;
        }

        if (length > (size_t)MAX_BOARD_LENGTH) {
            fprintf(stderr, "That string is too long. Try again.\n");
            continue;
        }

        if (!start_string_is_valid(line)) {
            fprintf(stderr,
                    "Use only the digits 5 and 7, and do not leave it empty.\n");
            continue;
        }

        strcpy(current_board, line);
        return 0;
    }
}

/*
 * create_and_open_pipes
 * Remove leftover pipe names from an old run, then create both
 * named pipes. Open the write end toward player 2 first. That open
 * waits until player 2 opens the matching read end. Then open the
 * read end from player 2.
 *
 * write_descriptor - filled with the write end toward player 2
 * read_descriptor  - filled with the read end from player 2
 * return 0 if it worked, 1 if it failed
 */
int create_and_open_pipes(int *write_descriptor, int *read_descriptor)
{
    unlink(PIPE_PLAYER1_TO_PLAYER2);
    unlink(PIPE_PLAYER2_TO_PLAYER1);

    if (mkfifo(PIPE_PLAYER1_TO_PLAYER2, PIPE_PERMISSIONS) == -1) {
        perror(PIPE_PLAYER1_TO_PLAYER2);
        return 1;
    }
    if (mkfifo(PIPE_PLAYER2_TO_PLAYER1, PIPE_PERMISSIONS) == -1) {
        perror(PIPE_PLAYER2_TO_PLAYER1);
        unlink(PIPE_PLAYER1_TO_PLAYER2);
        return 1;
    }

    printf("Player 1 waiting for player 2 to open the pipes...\n");

    *write_descriptor = open(PIPE_PLAYER1_TO_PLAYER2, O_WRONLY);
    if (*write_descriptor == -1) {
        perror(PIPE_PLAYER1_TO_PLAYER2);
        unlink(PIPE_PLAYER1_TO_PLAYER2);
        unlink(PIPE_PLAYER2_TO_PLAYER1);
        return 1;
    }

    *read_descriptor = open(PIPE_PLAYER2_TO_PLAYER1, O_RDONLY);
    if (*read_descriptor == -1) {
        perror(PIPE_PLAYER2_TO_PLAYER1);
        close(*write_descriptor);
        unlink(PIPE_PLAYER1_TO_PLAYER2);
        unlink(PIPE_PLAYER2_TO_PLAYER1);
        return 1;
    }

    return 0;
}

/*
 * send_board
 * Write the board characters, then a newline.
 * An empty board is only a newline. That is how the other player
 * learns the board is gone.
 *
 * write_descriptor - write end of one named pipe
 * current_board    - current string; empty string means the board is gone
 * return 0 if it worked, 1 if it failed
 */
int send_board(int write_descriptor, const char *current_board)
{
    size_t length;
    ssize_t bytes_written;
    char newline;

    length = strlen(current_board);
    if (length > 0) {
        bytes_written = write(write_descriptor, current_board, length);
        if (bytes_written != (ssize_t)length) {
            perror("send_board");
            return 1;
        }
    }

    newline = '\n';
    bytes_written = write(write_descriptor, &newline, 1);
    if (bytes_written != 1) {
        perror("send_board");
        return 1;
    }

    return 0;
}

/*
 * receive_board
 * Read one byte at a time until a newline.
 * Store the characters in current_board and add a C string terminator.
 * A message that is only a newline becomes an empty board.
 *
 * read_descriptor - read end of one named pipe
 * current_board   - caller array, at least MAX_BOARD_LENGTH + 1 bytes
 * return 0 if it worked, 1 if the pipe closed or the read failed
 */
int receive_board(int read_descriptor, char *current_board)
{
    int index;
    ssize_t bytes_read;
    char incoming_character;

    index = 0;
    while (index < MAX_BOARD_LENGTH) {
        bytes_read = read(read_descriptor, &incoming_character, 1);
        if (bytes_read == 0) {
            fprintf(stderr, "The other player closed the pipe.\n");
            current_board[0] = '\0';
            return 1;
        }
        if (bytes_read == -1) {
            perror("receive_board");
            current_board[0] = '\0';
            return 1;
        }
        if (incoming_character == '\n') {
            current_board[index] = '\0';
            return 0;
        }
        current_board[index] = incoming_character;
        index++;
    }

    current_board[MAX_BOARD_LENGTH] = '\0';
    fprintf(stderr, "Received a board longer than MAX_BOARD_LENGTH.\n");
    return 1;
}

/*
 * apply_player1_move
 * Shorten one run of the same digit by one character.
 *
 * Strategy: use the longest run. If two runs tie, use the leftmost.
 * Remove the last character of that run so the rest of the board
 * stays in the same order.
 *
 * current_board - in/out string, not including a newline
 */
void apply_player1_move(char *current_board)
{
    int index;
    int board_length;
    int run_start;
    int run_length;
    int best_start;
    int best_length;
    int remove_at;

    board_length = (int)strlen(current_board);
    if (board_length == 0) {
        return;
    }

    best_start = 0;
    best_length = 1;
    run_start = 0;

    for (index = 1; index <= board_length; index++) {
        if (index == board_length ||
            current_board[index] != current_board[run_start]) {
            run_length = index - run_start;
            if (run_length > best_length) {
                best_start = run_start;
                best_length = run_length;
            }
            run_start = index;
        }
    }

    remove_at = best_start + best_length - 1;
    memmove(current_board + remove_at,
            current_board + remove_at + 1,
            (size_t)(board_length - remove_at));
}

/*
 * board_is_winner_flag
 * Return 1 if current_board is the single character 1.
 * That message means the other player already lost.
 *
 * current_board - the message just received
 */
int board_is_winner_flag(const char *current_board)
{
    return current_board[0] == WINNER_FLAG && current_board[1] == '\0';
}

/*
 * close_and_remove_pipes
 * Close both descriptors and remove both named-pipe files.
 *
 * write_descriptor - write end toward player 2
 * read_descriptor  - read end from player 2
 */
void close_and_remove_pipes(int write_descriptor, int read_descriptor)
{
    if (write_descriptor >= 0) {
        close(write_descriptor);
    }
    if (read_descriptor >= 0) {
        close(read_descriptor);
    }
    unlink(PIPE_PLAYER1_TO_PLAYER2);
    unlink(PIPE_PLAYER2_TO_PLAYER1);
}

/*
 * main
 * Create the pipes, read the opening board, move first, then loop
 * on receive / check / move / send until the game ends.
 *
 * return 0 if the game finished, 1 if setup or a pipe call failed
 */
int main(void)
{
    char current_board[MAX_BOARD_LENGTH + 1];
    int write_descriptor;
    int read_descriptor;
    char winner_message[2];

    write_descriptor = -1;
    read_descriptor = -1;
    current_board[0] = '\0';
    winner_message[0] = WINNER_FLAG;
    winner_message[1] = '\0';

    if (create_and_open_pipes(&write_descriptor, &read_descriptor) != 0) {
        return 1;
    }

    if (read_opening_board(current_board) != 0) {
        close_and_remove_pipes(write_descriptor, read_descriptor);
        return 1;
    }

    printf("Player 1 opening board: %s\n", current_board);
    apply_player1_move(current_board);
    printf("Player 1 sends: %s\n", current_board);
    if (send_board(write_descriptor, current_board) != 0) {
        close_and_remove_pipes(write_descriptor, read_descriptor);
        return 1;
    }

    while (1) {
        if (receive_board(read_descriptor, current_board) != 0) {
            close_and_remove_pipes(write_descriptor, read_descriptor);
            return 1;
        }

        if (current_board[0] == '\0') {
            printf("Player 1 lost.\n");
            if (send_board(write_descriptor, winner_message) != 0) {
                close_and_remove_pipes(write_descriptor, read_descriptor);
                return 1;
            }
            close_and_remove_pipes(write_descriptor, read_descriptor);
            return 0;
        }

        if (board_is_winner_flag(current_board)) {
            printf("Player 1 won.\n");
            close_and_remove_pipes(write_descriptor, read_descriptor);
            return 0;
        }

        printf("Player 1 received: %s\n", current_board);
        apply_player1_move(current_board);
        printf("Player 1 sends: %s\n", current_board);
        if (send_board(write_descriptor, current_board) != 0) {
            close_and_remove_pipes(write_descriptor, read_descriptor);
            return 1;
        }
    }
}
